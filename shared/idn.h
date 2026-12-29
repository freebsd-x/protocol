#pragma once
// A domain name in any script as DNS takes it: each label that isn't ASCII becomes "xn--" and its
// Punycode (RFC 3492), as browsers send 한국.kr (xn--3e0b707e.kr). Our own (MIT), so that curl
// needn't bring libidn2 and libunistring (GPL and LGPL) for it. Pure logic.
//
// What's done to a label before: ASCII letters made small, and the full stop's other forms
// (。．｡) taken as one. Not done: the whole of IDNA2008's mapping (case of other scripts,
// compatibility forms). A name that needs it is sent as typed and found or not found by DNS;
// Hangul, Han, kana and most scripts need none.

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fbx::shared::idn {

namespace detail {

// UTF-8 → code points; nothing if it isn't UTF-8.
inline std::optional<std::vector<uint32_t>> points(std::string_view s) {
    std::vector<uint32_t> out;
    for (size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        uint32_t cp = 0;
        size_t n = 0;
        if (c < 0x80) { cp = c; n = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 4; }
        else return std::nullopt;
        if (i + n > s.size()) return std::nullopt;
        for (size_t k = 1; k < n; ++k) {
            const auto d = static_cast<unsigned char>(s[i + k]);
            if ((d & 0xC0) != 0x80) return std::nullopt;
            cp = cp << 6 | (d & 0x3F);
        }
        static constexpr uint32_t kLeast[] = {0, 0, 0x80, 0x800, 0x10000};
        if (cp < kLeast[n] || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return std::nullopt;
        out.push_back(cp);
        i += n;
    }
    return out;
}

inline char digit(uint32_t d) { return static_cast<char>(d < 26 ? 'a' + d : '0' + (d - 26)); }

inline uint32_t adapt(uint32_t delta, uint32_t points, bool first) {
    delta = first ? delta / 700 : delta / 2;
    delta += delta / points;
    uint32_t k = 0;
    while (delta > ((36 - 1) * 26) / 2) { delta /= 36 - 1; k += 36; }
    return k + (36 * delta) / (delta + 38);
}

}  // namespace detail

// One label's Punycode, without "xn--"; nothing if it would overflow (no real name does).
inline std::optional<std::string> punycode(const std::vector<uint32_t>& in) {
    std::string out;
    for (const uint32_t c : in) if (c < 0x80) out += static_cast<char>(c);
    const size_t basic = out.size();
    size_t handled = basic;
    if (basic > 0) out += '-';
    uint32_t n = 0x80, delta = 0, bias = 72;
    while (handled < in.size()) {
        uint32_t m = 0xFFFFFFFF;
        for (const uint32_t c : in) if (c >= n && c < m) m = c;
        const uint64_t step = static_cast<uint64_t>(m - n) * (handled + 1);
        if (delta + step > 0xFFFFFFFFull) return std::nullopt;
        delta += static_cast<uint32_t>(step);
        n = m;
        for (const uint32_t c : in) {
            if (c < n && ++delta == 0) return std::nullopt;
            if (c != n) continue;
            uint32_t q = delta;
            for (uint32_t k = 36;; k += 36) {
                const uint32_t t = k <= bias ? 1 : k >= bias + 26 ? 26 : k - bias;
                if (q < t) break;
                out += detail::digit(t + (q - t) % (36 - t));
                q = (q - t) / (36 - t);
            }
            out += detail::digit(q);
            bias = detail::adapt(delta, static_cast<uint32_t>(handled + 1), handled == basic);
            delta = 0;
            ++handled;
        }
        ++delta;
        ++n;
    }
    return out;
}

// The host as DNS takes it. Nothing if it isn't UTF-8 or a label would be longer than DNS allows
// (63 bytes); a name that's all ASCII comes back with its letters made small.
inline std::optional<std::string> toAscii(std::string_view host) {
    const auto all = detail::points(host);
    if (!all) return std::nullopt;
    std::vector<std::vector<uint32_t>> labels(1);
    for (uint32_t c : *all) {
        if (c == '.' || c == 0x3002 || c == 0xFF0E || c == 0xFF61) { labels.emplace_back(); continue; }
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        labels.back().push_back(c);
    }
    std::string out;
    for (size_t i = 0; i < labels.size(); ++i) {
        const auto& l = labels[i];
        bool ascii = true;
        for (const uint32_t c : l) if (c >= 0x80) ascii = false;
        std::string part;
        if (ascii) for (const uint32_t c : l) part += static_cast<char>(c);
        else {
            const auto p = punycode(l);
            if (!p) return std::nullopt;
            part = "xn--" + *p;
        }
        if (part.size() > 63) return std::nullopt;
        if (i) out += '.';
        out += part;
    }
    return out;
}

// A whole address with its host as DNS takes it: "https://한국.kr/길?q=1" → "https://xn--3e0b707e.kr/길?q=1".
// Only the host changes (the path is the server's business); a host written with %-escapes is read
// as the UTF-8 they stand for. An address whose host is ASCII, an IPv6 one, or one that can't be
// read is given back as it is: then DNS says whether it's there.
inline std::string urlToAscii(const std::string& url) {
    const size_t scheme = url.find("://");
    if (scheme == std::string::npos) return url;
    const size_t start = scheme + 3;
    const size_t end = std::min(url.size(), url.find_first_of("/?#", start));
    std::string_view auth(url.data() + start, end - start);
    const size_t at = auth.rfind('@');
    const size_t host_at = at == std::string_view::npos ? 0 : at + 1;
    std::string_view host = auth.substr(host_at);
    if (host.starts_with('[')) return url;                         // IPv6
    const size_t colon = host.rfind(':');
    std::string_view port = colon == std::string_view::npos ? std::string_view{} : host.substr(colon);
    if (colon != std::string_view::npos) host = host.substr(0, colon);
    bool plain = true;
    for (const char c : host) if (static_cast<unsigned char>(c) >= 0x80 || c == '%') plain = false;
    if (plain) return url;
    std::string decoded;                                          // (%ED%95%9C → 한)
    for (size_t i = 0; i < host.size(); ++i) {
        const auto hex = [](char c) -> int { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
        if (host[i] == '%' && i + 2 < host.size() && hex(host[i + 1]) >= 0 && hex(host[i + 2]) >= 0) {
            decoded += static_cast<char>(hex(host[i + 1]) * 16 + hex(host[i + 2]));
            i += 2;
        } else decoded += host[i];
    }
    const auto ascii = toAscii(decoded);
    if (!ascii) return url;
    return url.substr(0, start) + std::string(auth.substr(0, host_at)) + *ascii + std::string(port) + url.substr(end);
}

}  // namespace fbx::shared::idn
