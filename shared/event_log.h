#pragma once
// The moments that matter, said once each, in one form the log can be searched by
// (`xlog --events`):
//
//   [event] Screen locked (Super+L)
//   [event] Screen on, woken by key 30 (down)
//   [event] [ERROR] The shell crashed: Segmentation fault; starting another in 1 s
//
// started, signed in and out, locked and unlocked (and why), the screen dimmed, off
// and woken (and by what), the lid, sleep and waking from it, crashes and restarts,
// the GPU stopping, the desktop stopping. Everything else stays as it was: detail,
// for when an event says where to look.
//
// One write(2) for the whole line: whichever thread says it, it isn't mixed into
// another's (a pipe takes up to PIPE_BUF bytes at once). What std::cout and printf
// hold is written first, so the event comes after the lines said before it.
//
// Each event also goes to the system log (syslog(3), as the program's own name:
// freebsdx, xshell), which the package sends to /var/log/freebsdx.log, kept by
// newsyslog and readable by root and wheel: the computer's own record, there when
// a session's log isn't. The session log, with everything else, stays in the
// person's home. Not from tests: FBX_NO_SYSLOG=1 (set by --headless and by e2e).

#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <syslog.h>
#include <unistd.h>

namespace fbx::event {

enum class Level { Info, Warn, Error };

// The line as it's written, without the newline.
inline std::string line(Level level, std::string_view what) {
    std::string s = "[event] ";
    if (level == Level::Warn) s += "[WARN] ";
    else if (level == Level::Error) s += "[ERROR] ";
    s += what;
    return s;
}

inline bool toSystemLog() noexcept {
    static const bool yes = [] {
        const char* no = std::getenv("FBX_NO_SYSLOG");
        return !(no && *no && *no != '0');
    }();
    return yes;
}

inline void say(Level level, std::string_view what) noexcept {
    try {
        if (toSystemLog()) {
            // (Numbers, not LOG_INFO and the like: shared/logger.h takes those names for
            // its own macros. syslog(3): 3 error, 4 warning, 6 info; LOG_USER is 1 << 3.)
            constexpr int kErr = 3, kWarning = 4, kInfo = 6, kUser = 1 << 3;
            const int pri = level == Level::Error ? kErr : level == Level::Warn ? kWarning : kInfo;
            const std::string_view tag = level == Level::Error ? "[ERROR] " : level == Level::Warn ? "[WARN] " : "";
            ::syslog(kUser | pri, "%.*s%.*s", static_cast<int>(tag.size()), tag.data(),
                     static_cast<int>(what.size()), what.data());
        }
        std::string s = line(level, what);
        s += '\n';
        std::fflush(stdout);   // (std::cout is synced with stdio: this is its buffer too)
        for (std::size_t done = 0; done < s.size();) {
            const ssize_t n = ::write(STDOUT_FILENO, s.data() + done, s.size() - done);
            if (n <= 0) return;
            done += static_cast<std::size_t>(n);
        }
    } catch (...) {}
}

inline void info(std::string_view what) noexcept { say(Level::Info, what); }
inline void warn(std::string_view what) noexcept { say(Level::Warn, what); }
inline void error(std::string_view what) noexcept { say(Level::Error, what); }

}  // namespace fbx::event
