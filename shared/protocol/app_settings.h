#pragma once

#include <cstddef>
#include <cstdint>

namespace fbx::shared {

// ── AppSettings — com.freebsdx.AppSettings ────────────────────────────────────
// What an app remembers between starts (its zoom, its volume): small values by
// name, kept for each app by the compositor, since a sandboxed app can open no file.
// An app reads and changes only its own: which app is asking goes by the program it
// runs, not by anything it says. Removing an app removes them.
// A name is 1-31 of a-z 0-9 . _ - ; a value is text without control characters.

enum class AppSettingsOpcode : uint32_t {
    Get      = 0x01,   // AppSetting (name_) → AppSetting, found_ = 1 if there is one
    Set      = 0x02,   // AppSetting → AppSetting, found_ = 1 if kept; an empty value removes it
    ResetAll = 0x03,   // Settings and the shell only: every app's, and where their windows
                       // were → uint32_t, how many apps had any
    // The shell only (the widgets board, #40): AppSetting, name_ "app/name", one of
    // kShownToShell → AppSetting, found_ = 1 if there is one. No other app's, no other name.
    Shown    = 0x04,
};

struct AppSetting {
    char     name_[32];
    char     value_[216];
    uint32_t found_;
    uint32_t pad_;
};
static_assert(sizeof(AppSetting) == 256);

inline constexpr size_t kMaxAppSettings = 64;   // for one app
// What the shell may read of an app's (Shown): Clock's world clocks, Weather's °C or °F.
inline constexpr const char* kShownToShell[] = {"com.freebsdx.clock/cities", "com.freebsdx.weather/unit"};

}  // namespace fbx::shared
