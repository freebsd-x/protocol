#pragma once
// Small letters, for finding whatever the case: Latin (Vietnamese and full-width ones too),
// Greek and Cyrillic; the rest has no case. A text is as long as it was, so that a place found
// in the one is the same place in the other.

#include <cstddef>
#include <string>
#include <string_view>

namespace fbx::shared {

[[nodiscard]] constexpr char32_t lowerCase(char32_t c) noexcept {
    if (c < 0x80) return c >= U'A' && c <= U'Z' ? c + 32 : c;
    if ((c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3AB && c != 0x3A2) || (c >= 0x410 && c <= 0x42F) || (c >= 0xFF21 && c <= 0xFF3A)) return c + 32;
    if (c >= 0x400 && c <= 0x40F) return c + 80;
    if (c == 0x386) return 0x3AC;
    if (c >= 0x388 && c <= 0x38A) return c + 37;
    if (c == 0x38C) return 0x3CC;
    if (c == 0x38E || c == 0x38F) return c + 63;
    if (c == 0x178) return 0xFF;
    // Capital and small in turn. (Not the Turkish pair of i's: they aren't each other's.)
    if ((c >= 0x100 && c <= 0x12F) || (c >= 0x132 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x1A0 && c <= 0x1A5) ||
        (c >= 0x1DE && c <= 0x1EF) || (c >= 0x1F8 && c <= 0x21F) || (c >= 0x222 && c <= 0x233) || (c >= 0x460 && c <= 0x481) ||
        (c >= 0x48A && c <= 0x4BF) || (c >= 0x4D0 && c <= 0x52F) || (c >= 0x1E00 && c <= 0x1E95) || (c >= 0x1EA0 && c <= 0x1EFF)) return c | 1;
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E) || c == 0x1AF || c == 0x1B0 || (c >= 0x1CD && c <= 0x1DC)) return c + (c & 1);
    return c;
}

// The capital of a small letter: the one whose small letter it is.
[[nodiscard]] constexpr char32_t upperCase(char32_t c) noexcept {
    if (c < 0x80) return c >= U'a' && c <= U'z' ? c - 32 : c;
    if (c == 0xFF) return 0x178;
    for (const char32_t back : {32, 1, 80, 37, 38, 63, 64})
        if (lowerCase(c - back) == c) return c - back;
    return c;
}

// Each letter of `text` as `to` has it, in as many bytes. (Bytes that aren't UTF-8 are as they were.)
template <class To>
[[nodiscard]] std::string eachLetter(std::string_view text, To to) {
    std::string out(text);
    const auto on = [&](std::size_t i) { return i < out.size() && (static_cast<unsigned char>(out[i]) & 0xC0) == 0x80 ? static_cast<char32_t>(static_cast<unsigned char>(out[i]) & 0x3F) : 0x100000; };
    for (std::size_t i = 0; i < out.size(); ++i) {
        const auto c = static_cast<unsigned char>(out[i]);
        if (c < 0x80) {
            out[i] = static_cast<char>(to(static_cast<char32_t>(c)));
        } else if (c >= 0xC3 && c <= 0xD4 && on(i + 1) < 0x40) {
            const char32_t l = to((c & 0x1Fu) << 6 | on(i + 1));
            out[i] = static_cast<char>(0xC0 | l >> 6), out[i + 1] = static_cast<char>(0x80 | (l & 0x3F));
            ++i;
        } else if ((c == 0xE1 || c == 0xEF) && on(i + 1) < 0x40 && on(i + 2) < 0x40) {
            const char32_t l = to((c & 0x0Fu) << 12 | on(i + 1) << 6 | on(i + 2));
            out[i + 1] = static_cast<char>(0x80 | (l >> 6 & 0x3F)), out[i + 2] = static_cast<char>(0x80 | (l & 0x3F));
            i += 2;
        }
    }
    return out;
}
[[nodiscard]] inline std::string lowerCase(std::string_view text) { return eachLetter(text, [](char32_t c) { return lowerCase(c); }); }
[[nodiscard]] inline std::string upperCase(std::string_view text) { return eachLetter(text, [](char32_t c) { return upperCase(c); }); }
// Each word with a capital first, the rest small.
[[nodiscard]] inline std::string titleCase(std::string_view text) {
    bool first = true;
    return eachLetter(text, [&first](char32_t c) {
        const bool space = c == U' ' || (c >= U'\t' && c <= U'\r');
        const char32_t to = first ? upperCase(c) : lowerCase(c);
        first = space;
        return to;
    });
}

}  // namespace fbx::shared
