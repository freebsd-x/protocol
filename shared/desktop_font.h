// The desktop's font, as the person chose it in Settings > Appearance: the standard, or
// X Hangul, our own (sdk/xrender/hangul), for Korean text or for Korean and English. One word in
// the desktop folder (app_data.h): "x-hangul", "x-hangul-all", or anything else for the standard
// (so a program from before the second reads it as the standard). The compositor's font service
// writes it (SetDesktopFont), and a second word after it if X Hangul is in another style:
// "round" or "serif" (a program from before the styles reads the first alone); each program reads it once, when it first draws text, so an
// app opened after a change has it, and the shell and the lock screen after the next sign-in.
#pragma once

#include <cstdint>
#include <fstream>
#include <string>

#include "shared/app_data.h"

namespace fbx::shared::desktopfont {

enum class Font : uint32_t { Standard = 0, XHangul = 1, XHangulAll = 2 };   // (Korean; Korean and English)

enum class Style : uint32_t { Plain = 0, Round = 1, Serif = 2 };   // X Hangul's

inline constexpr const char* kName = "desktop-font";

// Where it's kept; nothing made or moved (each app reads it, and only the service writes).
inline std::string path() { return appdata::dirOf(appdata::kDesktop, false) + "/" + kName; }

inline const char* word(Font f) noexcept {
    return f == Font::XHangul ? "x-hangul" : f == Font::XHangulAll ? "x-hangul-all" : "standard";
}

// Missing, unreadable or not known: the standard.
inline Font fromWord(const std::string& w) noexcept {
    return w == "x-hangul" ? Font::XHangul : w == "x-hangul-all" ? Font::XHangulAll : Font::Standard;
}

inline Font read(const std::string& at = path()) {
    std::ifstream f(at);
    std::string w;
    if (!(f >> w)) return Font::Standard;
    return fromWord(w);
}

inline const char* styleWord(Style s) noexcept {
    return s == Style::Round ? "round" : s == Style::Serif ? "serif" : "plain";
}

// X Hangul's style, kept while the standard font is chosen too. Missing or not known: plain.
inline Style readStyle(const std::string& at = path()) {
    std::ifstream f(at);
    std::string w, s;
    if (!(f >> w >> s)) return Style::Plain;
    return s == "round" ? Style::Round : s == "serif" ? Style::Serif : Style::Plain;
}

// The file's line.
inline std::string line(Font f, Style s) {
    return s == Style::Plain ? std::string(word(f)) : std::string(word(f)) + " " + styleWord(s);
}

inline Style styleFromWire(uint32_t v) noexcept { return v == 1 ? Style::Round : v == 2 ? Style::Serif : Style::Plain; }

inline Font fromWire(uint32_t v) noexcept { return v == 1 ? Font::XHangul : v == 2 ? Font::XHangulAll : Font::Standard; }

}  // namespace fbx::shared::desktopfont
