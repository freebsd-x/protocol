#pragma once
// The moments that matter, said once each, in one form the log can be searched by
// (`xlogs --events`):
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

#include <cstdio>
#include <string>
#include <string_view>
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

inline void say(Level level, std::string_view what) noexcept {
    try {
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
