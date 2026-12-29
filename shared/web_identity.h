#pragma once

#include <cstdint>
#include <string_view>

// What the Browser says it is, the same to a site's server (xfetch's User-Agent) and to
// its pages' scripts (navigator.userAgent, xweb). A site may compare the two.

namespace fbx::shared {

inline constexpr char kWebUserAgent[] = "Mozilla/5.0 (X11; FreeBSD amd64) AppleWebKit/537.36 (KHTML, like Gecko) xweb/1.0";

// And which language it asks sites for, the desktop's: to a server (Accept-Language) and to
// scripts (navigator.language, navigator.languages) the same.
struct WebLanguage { const char *language, *header, *first, *second, *third; };
inline constexpr WebLanguage kWebLanguages[] = {
    {"en", "Accept-Language: en-US,en;q=0.9", "en-US", "en", nullptr},
    {"ko", "Accept-Language: ko-KR,ko;q=0.9,en-US;q=0.8,en;q=0.7", "ko-KR", "ko", "en-US"},
};
// Its number, by a locale ("ko_KR.UTF-8") or a language ("ko"); English's for others.
constexpr uint32_t webLanguage(std::string_view locale) noexcept {
    for (uint32_t i = 0; i < sizeof(kWebLanguages) / sizeof(kWebLanguages[0]); ++i)
        if (locale.substr(0, 2) == kWebLanguages[i].language && (locale.size() == 2 || locale[2] == '_' || locale[2] == '-')) return i;
    return 0;
}
constexpr const WebLanguage& webLanguageAt(uint32_t n) noexcept {
    return kWebLanguages[n < sizeof(kWebLanguages) / sizeof(kWebLanguages[0]) ? n : 0];
}

}  // namespace fbx::shared
