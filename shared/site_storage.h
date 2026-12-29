#pragma once
// What a site's scripts keep with localStorage, as it goes between the browser and xfetch
// (kFetchDocStorage) and as xfetch keeps it: one change after another, applied in order.
// Text is UTF-16 as scripts have it (half a pair too), each preceded by its length.
//   'S' <key> <value>   kept        'D' <key>   removed        'C'   all of it removed
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fbx::shared::site_storage {

struct Change {
    char           op = 'S';
    std::u16string key, value;
};

inline constexpr size_t kMaxUnits = 5u << 20;   // a site address's keys and values together, UTF-16 units
inline constexpr size_t kMaxItems = 10'000;

namespace detail {
inline void put(std::string& out, const std::u16string& s) {
    const auto n = static_cast<uint32_t>(s.size());
    for (int i = 0; i < 4; ++i) out += static_cast<char>((n >> (8 * i)) & 0xFF);
    for (const char16_t c : s) {
        out += static_cast<char>(c & 0xFF);
        out += static_cast<char>(c >> 8);
    }
}
inline bool take(std::string_view& in, std::u16string& s) {
    const auto byte = [&in](size_t i) { return static_cast<uint32_t>(static_cast<unsigned char>(in[i])); };
    if (in.size() < 4) return false;
    const size_t n = byte(0) | byte(1) << 8 | byte(2) << 16 | byte(3) << 24;
    in.remove_prefix(4);
    if (n > in.size() / 2) return false;
    s.resize(n);
    for (size_t i = 0; i < n; ++i) s[i] = static_cast<char16_t>(byte(2 * i) | byte(2 * i + 1) << 8);
    in.remove_prefix(2 * n);
    return true;
}
}  // namespace detail

inline void encode(std::string& out, char op, const std::u16string& key, const std::u16string& value) {
    out += op;
    if (op != 'C') detail::put(out, key);
    if (op == 'S') detail::put(out, value);
}

// False if it isn't whole and right: then none of it is to be used.
[[nodiscard]] inline bool decode(std::string_view in, std::vector<Change>& out) {
    out.clear();
    while (!in.empty()) {
        Change c;
        c.op = in.front();
        in.remove_prefix(1);
        if (c.op != 'S' && c.op != 'D' && c.op != 'C') return false;
        if (c.op != 'C' && !detail::take(in, c.key)) return false;
        if (c.op == 'S' && !detail::take(in, c.value)) return false;
        out.push_back(std::move(c));
    }
    return true;
}

}  // namespace fbx::shared::site_storage
