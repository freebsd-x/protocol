#pragma once
// Korean names from a Mac are written letter by letter (ㅎㅏㄴ, U+1112 U+1161 U+11AB): they look
// like others', and aren't the same bytes.

#include <cstdint>
#include <string>
#include <string_view>

namespace fbx::shared {

// With whole syllables (한), as a keyboard writes them; everything else as it is.
[[nodiscard]] inline std::string wholeSyllables(std::string_view s) {
    // One of those letters, all three bytes long: U+1100–U+11FF is E1 84 80 – E1 87 BF.
    const auto letter = [s](size_t i) -> uint32_t {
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
