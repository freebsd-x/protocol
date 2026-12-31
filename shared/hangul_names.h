#pragma once
// Names from a Mac are written in parts, Korean letter by letter (ㅎㅏㄴ, U+1112 U+1161 U+11AB),
// é as e and its accent, が as か and its mark: they look like others', and aren't the same bytes.

#include "marked_letters.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace fbx::shared {

// With each letter and its marks as one, where there is such a letter. Never longer than it was.
[[nodiscard]] inline std::string wholeLetters(std::string_view s) {
    // The one character at `i` (whole, two or three bytes), 0 if it's something else.
    const auto read = [s](size_t i, size_t& bytes) -> char32_t {
        const auto at = [s, i](size_t n) { return i + n < s.size() ? static_cast<unsigned char>(s[i + n]) : 0u; };
        const auto more = [&](size_t n) { return (at(n) & 0xC0) == 0x80; };
        bytes = 1;
        if (at(0) < 0x80) return at(0);
        if (at(0) >= 0xC2 && at(0) <= 0xDF && more(1)) { bytes = 2; return (at(0) & 0x1Fu) << 6 | (at(1) & 0x3Fu); }
        if (at(0) >= 0xE0 && at(0) <= 0xEF && more(1) && more(2)) { bytes = 3; return (at(0) & 0x0Fu) << 12 | (at(1) & 0x3Fu) << 6 | (at(2) & 0x3Fu); }
        return 0;
    };
    std::string out;
    out.reserve(s.size());
    char32_t before = 0;                                 // the last letter, and where it is in `out`
    size_t from = 0;
    for (size_t i = 0, bytes = 1; i < s.size(); i += bytes) {
        const char32_t c = read(i, bytes);
        if (const char32_t whole = before && c >= 0x300 ? marked(before, c) : 0) {
            out.resize(from);
            if (whole >= 0x800) {
                out += static_cast<char>(0xE0 | whole >> 12);
                out += static_cast<char>(0x80 | (whole >> 6 & 0x3F));
            } else {
                out += static_cast<char>(0xC0 | whole >> 6);
            }
            out += static_cast<char>(0x80 | (whole & 0x3F));
            before = whole;
            continue;
        }
        before = c;
        from = out.size();
        out.append(s.substr(i, bytes));
    }
    return out;
}

// Whether there's something in it that would be whole: the marks are CC 80 – CD AF and E3 82 99/9A,
// the Korean letters E1 84 80 – E1 87 BF. (Quick: most names have none.)
[[nodiscard]] inline bool inParts(std::string_view s) noexcept {
    for (size_t i = 0; i + 1 < s.size(); ++i) {
        const auto a = static_cast<unsigned char>(s[i]), b = static_cast<unsigned char>(s[i + 1]);
        if (a < 0xCC || a > 0xE3) continue;
        if (a == 0xCC || (a == 0xCD && b <= 0xAF) || (a == 0xE1 && b >= 0x84 && b <= 0x87)) return true;
        if (a == 0xE3 && b == 0x82 && i + 2 < s.size() && (s[i + 2] == '\x99' || s[i + 2] == '\x9A')) return true;
    }
    return false;
}

// With whole syllables (한) and letters (é), as a keyboard writes them; everything else as it is.
[[nodiscard]] inline std::string wholeSyllables(std::string_view name) {
    if (!inParts(name)) return std::string(name);
    const std::string s = wholeLetters(name);
    // One of those letters, all three bytes long: U+1100–U+11FF is E1 84 80 – E1 87 BF.
    const auto letter = [&s](size_t i) -> uint32_t {
        if (i + 2 >= s.size() || s[i] != '\xE1') return 0;
        const auto b = static_cast<unsigned char>(s[i + 1]), c = static_cast<unsigned char>(s[i + 2]);
        return b >= 0x84 && b <= 0x87 && (c & 0xC0) == 0x80 ? 0x1000u | (b & 0x3Fu) << 6 | (c & 0x3Fu) : 0;
    };
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        const uint32_t first = letter(i), vowel = first ? letter(i + 3) : 0;
        if (first < 0x1100 || first > 0x1112 || vowel < 0x1161 || vowel > 0x1175) { out += s[i++]; continue; }
        const uint32_t last = letter(i + 6);
        const bool closed = last >= 0x11A8 && last <= 0x11C2;
        const uint32_t u = 0xAC00 + ((first - 0x1100) * 21 + (vowel - 0x1161)) * 28 + (closed ? last - 0x11A7 : 0);
        out += static_cast<char>(0xE0 | u >> 12);
        out += static_cast<char>(0x80 | (u >> 6 & 0x3F));
        out += static_cast<char>(0x80 | (u & 0x3F));
        i += closed ? 9 : 6;
    }
    return out;
}

}  // namespace fbx::shared
