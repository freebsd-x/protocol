#pragma once
// The settings there are, what finds them, and how well a name is what was typed: the
// desktop's search and the Settings app look in the same list, so both open the same place.
#include <algorithm>
#include <string>
#include <string_view>

namespace find {

// Small letters (A–Z; Korean and the rest have none, or stay as they are).
inline std::string folded(std::string_view s) {
    std::string out(s);
    for (char& c : out) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}
inline bool inWord(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || static_cast<unsigned char>(c) >= 0x80; }

// How well `name` is what was typed: 0 (not at all) to 100 (it's the very name). Both folded.
inline int match(std::string_view typed, std::string_view name) {
    while (!typed.empty() && typed.front() == ' ') typed.remove_prefix(1);
    while (!typed.empty() && typed.back() == ' ') typed.remove_suffix(1);
    if (typed.empty() || name.empty()) return 0;
    if (typed == name) return 100;
    if (name.starts_with(typed)) return 90;
    // Where its words begin ("red" in "holiday_red.png").
    const auto begins = [name](size_t i) { return inWord(name[i]) && (i == 0 || !inWord(name[i - 1])); };
    for (size_t at = name.find(typed); at != name.npos; at = name.find(typed, at + 1)) if (begins(at)) return 75;
    // Its first letters: "te" for "text editor".
    if (typed.size() > 1 && typed.find(' ') == typed.npos) {
        std::string first;
        for (size_t i = 0; i < name.size(); ++i) if (begins(i)) first += name[i];
        if (first.starts_with(typed)) return 65;
    }
    if (name.find(typed) != name.npos) return 50;
    // All the words typed, in any order.
    if (typed.find(' ') == typed.npos) return 0;
    while (!typed.empty()) {
        const size_t sp = std::min(typed.find(' '), typed.size());
        if (sp && name.find(typed.substr(0, sp)) == name.npos) return 0;
        typed.remove_prefix(std::min(sp + 1, typed.size()));
    }
    return 40;
}

// `app`, and the place in it (what it's opened with). In Settings: a page (the first ones
// here), or something on one; it warns in its log of one it doesn't have.
struct Setting { const char* words; const char* label; const char* app; const char* section; };
inline constexpr Setting kSettings[] = {
    {"wifi wi-fi wireless ethernet internet", "Network", "com.freebsdx.settings", "network"},
    {"headphones keyboard mouse wireless pair", "Bluetooth", "com.freebsdx.settings", "bluetooth"},
    {"screen monitor resolution hidpi hdr vrr", "Display", "com.freebsdx.settings", "display"},
    {"theme look colours", "Appearance", "com.freebsdx.settings", "appearance"},
    {"audio speaker music", "Sound", "com.freebsdx.settings", "sound"},
    {"notices alerts cards", "Notifications", "com.freebsdx.settings", "notifications"},
    {"battery energy", "Power", "com.freebsdx.settings", "power"},
    {"password timeout", "Lock Screen", "com.freebsdx.settings", "lock"},
    {"pointer wheel trackpad click", "Mouse & Touchpad", "com.freebsdx.settings", "mouse"},
    {"typing hangul korean japanese", "Keyboard & Languages", "com.freebsdx.settings", "keyboard"},
    {"clock calendar", "Date & Time", "com.freebsdx.settings", "time"},
    {"programs", "Apps", "com.freebsdx.settings", "apps"},
    {"privacy allow access", "App Permissions", "com.freebsdx.settings", "permissions"},
    {"disk space full free zfs", "Storage", "com.freebsdx.settings", "storage"},
    {"disability help seeing hearing", "Accessibility", "com.freebsdx.settings", "accessibility"},
    {"vnc", "Remote Desktop", "com.freebsdx.settings", "remote"},
    {"about version update computer", "System", "com.freebsdx.settings", "system"},
    {"wireless internet password connect", "Wi-Fi", "com.freebsdx.settings", "wifi"},
    {"wireguard tunnel", "VPN", "com.freebsdx.settings", "vpn"},
    {"backlight dark bright", "Brightness", "com.freebsdx.settings", "brightness"},
    {"night light warm blue eyes", "Night Shift", "com.freebsdx.settings", "nightshift"},
    {"size zoom hidpi 200% bigger", "Display Scale", "com.freebsdx.settings", "scale"},
    {"light theme colour", "Dark Mode", "com.freebsdx.settings", "darkmode"},
    {"color colour blue purple orange", "Accent Colour", "com.freebsdx.settings", "accent"},
    {"background picture photo", "Wallpaper", "com.freebsdx.settings", "wallpaper"},
    {"loud quiet mute silent", "Volume", "com.freebsdx.settings", "volume"},
    {"speaker headphones hdmi", "Output Device", "com.freebsdx.settings", "output"},
    {"quiet silence dnd focus", "Do Not Disturb", "com.freebsdx.settings", "dnd"},
    {"mute which apps", "Notifications from Apps", "com.freebsdx.settings", "senders"},
    {"suspend idle", "Sleep After", "com.freebsdx.settings", "sleep"},
    {"laptop close", "When the Lid Closes", "com.freebsdx.settings", "lid"},
    {"shut down reboot off turn", "Restart or Shut Down", "com.freebsdx.settings", "leave"},
    {"performance saver cpu speed balanced", "Power Profile", "com.freebsdx.settings", "profiles"},
    {"auto idle", "Lock Screen After", "com.freebsdx.settings", "locktime"},
    {"idle dark timeout", "Turn Screen Off After", "com.freebsdx.settings", "screenoff"},
    {"matrix wallpaper", "Lock Screen Background", "com.freebsdx.settings", "lockbackground"},
    {"fast slow mouse acceleration", "Pointer Speed", "com.freebsdx.settings", "pointer"},
    {"natural wheel reverse", "Scroll Direction", "com.freebsdx.settings", "scrolling"},
    {"trackpad tap click", "Touchpad", "com.freebsdx.settings", "touchpad"},
    {"qwerty dvorak german french", "Keyboard Layout", "com.freebsdx.settings", "layout"},
    {"hangul korean japanese input method ime", "Input Language", "com.freebsdx.settings", "language"},
    {"hold key delay fast", "Key Repeat", "com.freebsdx.settings", "repeat"},
    {"hotkeys super keys", "Keyboard Shortcuts", "com.freebsdx.settings", "shortcuts"},
    {"clock zone utc city", "Time Zone", "com.freebsdx.settings", "timezone"},
    {"24 hour am pm clock format", "12 or 24-Hour Clock", "com.freebsdx.settings", "hour12"},
    {"open with browser editor viewer", "Default Apps", "com.freebsdx.settings", "defaults"},
    {"login autostart start boot", "Startup Apps", "com.freebsdx.settings", "startup"},
    {"forget window places", "Reset App Settings", "com.freebsdx.settings", "reset"},
    {"webcam privacy block", "Camera and Microphone", "com.freebsdx.settings", "devices"},
    {"music pictures read take back", "Folders Apps May Read", "com.freebsdx.settings", "folders"},
    {"developer screenshot terminal", "Screen Capture from the Terminal", "com.freebsdx.settings", "developer"},
    {"usb drive memory card plug open", "USB Sticks and Cards", "com.freebsdx.settings", "sticks"},
    {"black white colours", "High Contrast", "com.freebsdx.settings", "contrast"},
    {"font bigger letters", "Text Size", "com.freebsdx.settings", "textsize"},
    {"pointer bigger mouse", "Cursor Size", "com.freebsdx.settings", "cursorsize"},
    {"zoom enlarge", "Magnifier", "com.freebsdx.settings", "magnifier"},
    {"animation sliding", "Reduce Motion", "com.freebsdx.settings", "motion"},
    {"speak voice blind", "Screen Reader", "com.freebsdx.settings", "reader"},
    {"slow bounce shift", "Sticky Keys", "com.freebsdx.settings", "stickykeys"},
    {"seat monitor", "Seats", "com.freebsdx.settings", "seats"},
    {"typeface letters", "Fonts", "com.freebsdx.fontmanager", ""},
    {"partition zfs snapshots drive format", "Disks", "com.freebsdx.diskmanager", ""},
    {"install remove packages software updates", "Installed Apps", "com.freebsdx.appmanager", ""},
};
// The label counts more than the other words it's found by.
inline int match(std::string_view typed, const Setting& s) {
    const int by_label = match(typed, folded(s.label)), by_word = typed.size() > 1 ? match(typed, std::string_view(s.words)) : 0;
    return std::max(by_label, by_word >= 75 ? 70 : by_word == 40 ? 40 : 0);
}

}  // namespace find
