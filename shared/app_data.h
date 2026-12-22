// Where each app's data is kept, and the desktop's own: one folder per app,
//   ~/.local/share/freebsdx/<app id>/   what it keeps (notes, mail, history…)
//   ~/.cache/freebsdx/<app id>/         what can be fetched or made again
// and the desktop's own (theme, permissions, notices…) in .../freebsdx/desktop/.
// Its settings stay in ~/.config/freebsd-x/app-settings/<app id>/ (AppSettings).
//
// Data used to be scattered in the home folder (~/.freebsdx-mail, ~/.freebsdx/notes…):
// data()/cache() put each old file or folder where it goes now, once, by renaming it (the
// same file system, so nothing is copied and nothing is half moved), the first time
// it's asked for, by the desktop's services or by an app that opens its own files
// (Mail, Music, the Assistant); moveOld() does them all as the desktop starts. ($XDG_DATA_HOME and
// $XDG_CACHE_HOME are honoured, as for apps installed by the person: app_discovery.)
#pragma once

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace fbx::shared::appdata {

inline constexpr std::string_view kDesktop = "desktop";

inline std::string home() {
    const char* h = std::getenv("HOME");
    return h && *h ? h : "/tmp";
}
inline std::string root(const char* xdg, const char* under_home) {
    const char* x = std::getenv(xdg);
    return (x && *x == '/' ? std::string(x) : home() + under_home) + "/freebsdx";
}
inline std::string dataRoot() { return root("XDG_DATA_HOME", "/.local/share"); }
inline std::string cacheRoot() { return root("XDG_CACHE_HOME", "/.cache"); }

// An id may name a folder: no "/", not "." or "..", not empty, not too long.
inline bool fits(std::string_view id) {
    if (id.empty() || id.size() > 63 || id == "." || id == ".." || id.front() == '.') return false;
    for (const char c : id)
        if (c == '/' || c == '\0' || static_cast<unsigned char>(c) < 0x20) return false;
    return true;
}

// mkdir -p, the folders the person's alone (0700).
inline void makeAll(const std::string& dir) {
    for (size_t at = 1; at != std::string::npos; ) {
        at = dir.find('/', at + 1);
        (void)::mkdir(dir.substr(0, at).c_str(), 0700);
    }
}

// What was where: `old` under the home folder, moved to `name` in the app's folder
// (data, or cache).
struct Move {
    std::string_view id, old, name;
    bool cache = false;
};
inline constexpr Move kMoves[] = {
    {kDesktop, ".freebsdx/app-permissions", "app-permissions"},
    {kDesktop, ".freebsdx/security-events", "security-events"},
    {kDesktop, ".freebsdx/crashes", "crashes"},
    {kDesktop, ".freebsdx/notifications", "notifications"},
    {kDesktop, ".freebsdx-theme", "theme"},
    {kDesktop, ".freebsdx-locale", "locale"},
    {kDesktop, ".freebsdx-clipboard-history", "clipboard-history"},
    {kDesktop, ".freebsdx-keychain", "keychain"},
    {kDesktop, ".freebsdx-proxy", "proxy"},
    {kDesktop, ".freebsdx-dns", "dns"},
    {kDesktop, ".freebsdx-wol", "wake-on-lan"},
    {kDesktop, ".freebsdx-pkg-trust", "package-trust"},
    {kDesktop, ".local/share/freebsdx/cookies.txt", "cookies.txt"},
    {kDesktop, ".freebsdx-catalog.json", "catalog.json", true},
    {"com.freebsdx.notes", ".freebsdx/notes", "notes"},
    {"com.freebsdx.calendar", ".freebsdx/calendar", "calendar"},
    {"com.freebsdx.contacts", ".freebsdx/contacts", "contacts"},
    {"com.freebsdx.clock", ".freebsdx/clock", "clock"},
    {"com.freebsdx.weather", ".freebsdx-weather", "places"},
    {"com.freebsdx.weather", ".freebsdx/weather", "reports", true},
    {"com.freebsdx.browser", ".freebsdx/browser", "browser"},
    {"com.freebsdx.browser", ".freebsdx-bookmarks", "bookmarks"},
    {"com.freebsdx.mail", ".freebsdx-mail", "mail"},
    {"com.freebsdx.musicplayer", ".freebsdx-music", "library"},
    {"com.freebsdx.assistant", ".freebsdx-assistant", "assistant"},
};

inline std::string dirOf(std::string_view id, bool cache) {
    return (cache ? cacheRoot() : dataRoot()) + "/" + std::string(fits(id) ? id : "unknown");
}

// A name beside `to` that isn't taken: "notes.bak", "notes.bak2"…; empty if none is.
inline std::string spare(const std::string& to, const char* tag) {
    for (int i = 1; i < 100; ++i) {
        const std::string p = to + "." + tag + (i > 1 ? std::to_string(i) : "");
        struct stat st{};
        if (::lstat(p.c_str(), &st) != 0) return p;
    }
    return {};
}
// Whether two files hold the same bytes.
inline bool sameFile(const std::string& a, const std::string& b) {
    FILE* fa = std::fopen(a.c_str(), "rb");
    FILE* fb = fa ? std::fopen(b.c_str(), "rb") : nullptr;
    bool same = fa && fb;
    char x[8192], y[8192];
    while (same) {
        const size_t n = std::fread(x, 1, sizeof x, fa), m = std::fread(y, 1, sizeof y, fb);
        if (n != m || std::char_traits<char>::compare(x, y, n) != 0) same = false;
        else if (n == 0) break;
    }
    if (fa) std::fclose(fa);
    if (fb) std::fclose(fb);
    return same;
}

// An old one put where it goes now. Where both are there (a program from before the
// move, still writing the old place, or a copy put back), nothing is lost: the same
// bytes, the old one goes; the old one newer, it's used and the one it replaces is
// kept as "<name>.bak"; the old one older, it's kept beside as "<name>.left". Folders,
// file by file. What was done where both were there is said in `told`.
inline void settle(const std::string& from, const std::string& to, std::vector<std::string>& told, int depth = 0) {
    struct stat f{}, t{};
    if (::lstat(from.c_str(), &f) != 0) return;
    if (::lstat(to.c_str(), &t) != 0) {
        makeAll(to.substr(0, to.rfind('/')));
        (void)std::rename(from.c_str(), to.c_str());
        return;
    }
    if (S_ISDIR(f.st_mode) && S_ISDIR(t.st_mode)) {
        if (depth > 8) return;
        std::vector<std::string> names;
        if (DIR* d = ::opendir(from.c_str())) {
            while (const dirent* e = ::readdir(d))
                if (std::string_view n = e->d_name; n != "." && n != "..") names.emplace_back(n);
            ::closedir(d);
        }
        for (const auto& n : names) settle(from + "/" + n, to + "/" + n, told, depth + 1);
        (void)::rmdir(from.c_str());                           // (only if empty)
        return;
    }
    if (S_ISREG(f.st_mode) && S_ISREG(t.st_mode) && sameFile(from, to)) {
        (void)::unlink(from.c_str());
        return;
    }
    const bool newer = f.st_mtim.tv_sec != t.st_mtim.tv_sec ? f.st_mtim.tv_sec > t.st_mtim.tv_sec
                                                           : f.st_mtim.tv_nsec > t.st_mtim.tv_nsec;
    if (newer) {
        const std::string bak = spare(to, "bak");
        if (bak.empty() || std::rename(to.c_str(), bak.c_str()) != 0) return;
        if (std::rename(from.c_str(), to.c_str()) != 0) { (void)std::rename(bak.c_str(), to.c_str()); return; }
        told.push_back(to + ": the newer copy was still in " + from + "; it's used now, the one it replaced is " + bak);
    } else {
        const std::string left = spare(to, "left");
        if (left.empty() || std::rename(from.c_str(), left.c_str()) != 0) return;
        told.push_back(to + ": an older copy was still in " + from + "; it's kept as " + left);
    }
}

// Each old one that's there put where it goes now (`only`: just that app's), with
// settle(). Then the old ~/.freebsdx/ goes, if that left it empty. Returns what was
// done where both were there (for the log).
inline std::vector<std::string> moveOld(std::string_view only = {}) {
    const std::string h = home();
    std::vector<std::string> told;
    for (const Move& m : kMoves) {
        if (!only.empty() && m.id != only) continue;
        settle(h + "/" + std::string(m.old), dirOf(m.id, m.cache) + "/" + std::string(m.name), told);
    }
    (void)::rmdir((h + "/.freebsdx").c_str());                 // (only if empty)
    return told;
}

// An app's own folder, made if it isn't there; and a file or folder in it.
inline std::string dataDir(std::string_view id) {
    const std::string d = dirOf(id, false);
    makeAll(d);
    return d;
}
inline std::string cacheDir(std::string_view id) {
    const std::string d = dirOf(id, true);
    makeAll(d);
    return d;
}
// (Whatever asks for one first gets it where it is now: its old one is moved here first,
// so a folder made early, as the crash handler's is, never leaves the old one behind.)
inline std::string placed(std::string_view id, std::string_view name, bool cache) {
    const std::string dir = cache ? cacheDir(id) : dataDir(id), to = dir + "/" + std::string(name);
    struct stat st{};
    if (::lstat(to.c_str(), &st) != 0)
        for (const Move& m : kMoves)
            if (m.id == id && m.name == name && m.cache == cache) {
                const std::string from = home() + "/" + std::string(m.old);
                if (::lstat(from.c_str(), &st) == 0) (void)std::rename(from.c_str(), to.c_str());
            }
    return to;
}
inline std::string data(std::string_view id, std::string_view name) { return placed(id, name, false); }
inline std::string cache(std::string_view id, std::string_view name) { return placed(id, name, true); }
inline std::string desktop(std::string_view name) { return data(kDesktop, name); }

}  // namespace fbx::shared::appdata
