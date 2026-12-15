#pragma once

// What an input method sends a text field (ImePreedit, ImeCommit): UTF-8 of any
// length over InputMessages, which hold 8 bytes each. Every part but the last has
// kImeMore set. The first part's char_value_ is how many bytes before the caret the
// text replaces (a commit that converts what was already typed).

#include "shared/protocol.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace fbx::shared {

inline constexpr uint32_t kImeMore = 0x100;      // in modifiers_, above the part's length
inline constexpr std::size_t kImeMaxText = 4096;

inline std::vector<InputMessage> imeMessages(InputEventType type, std::string_view text, uint32_t replace = 0) {
    text = text.substr(0, kImeMaxText);
    std::vector<InputMessage> out;
    do {
        const std::size_t n = std::min<std::size_t>(text.size(), 8);
        InputMessage m{};
        m.type_ = type;
        char part[8]{};
        std::memcpy(part, text.data(), n);
        std::memcpy(&m.value_a_, part, 4);
        std::memcpy(&m.value_b_, part + 4, 4);
        text.remove_prefix(n);
        m.modifiers_ = static_cast<uint32_t>(n) | (text.empty() ? 0u : kImeMore);
        m.char_value_ = out.empty() ? static_cast<int32_t>(replace) : 0;
        out.push_back(m);
    } while (!text.empty());
    return out;
}

// The receiving end: one for each field.
class ImeText {
public:
    // True once the text is whole: in text() and replace() till the next message.
    bool take(const InputMessage& m) {
        if (done_ || m.type_ != type_) { text_.clear(); replace_ = 0; first_ = true; }
        type_ = m.type_;
        done_ = false;
        if (first_) replace_ = static_cast<std::size_t>(std::max(m.char_value_, 0));
        first_ = false;
        const std::size_t n = std::min<std::size_t>(m.modifiers_ & 0xFF, 8);
        char part[8];
        std::memcpy(part, &m.value_a_, 4);
        std::memcpy(part + 4, &m.value_b_, 4);
        if (text_.size() + n <= kImeMaxText) text_.append(part, n);
        return done_ = !(m.modifiers_ & kImeMore);
    }
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    // Where the replaced text starts, given the text and the caret in it: never past
    // its start, nor inside a character.
    [[nodiscard]] std::size_t replaceFrom(std::string_view field, std::size_t caret) const noexcept {
        caret = std::min(caret, field.size());
        std::size_t from = caret - std::min(replace_, caret);
        while (from < caret && (static_cast<unsigned char>(field[from]) & 0xC0) == 0x80) ++from;
        return from;
    }

private:
    std::string text_;
    std::size_t replace_{0};
    InputEventType type_{};
    bool first_{true}, done_{true};
};

}  // namespace fbx::shared
