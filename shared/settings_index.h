#pragma once
// The settings there are, what finds them, and how well a name is what was typed: the
// desktop's search and the Settings app look in the same list, so both open the same place.
#include "shared/hangul_names.h"

#include <algorithm>
#include <string>
#include <string_view>

namespace find {

// Small letters (A–Z; Korean and the rest have none, or stay as they are), Korean in whole
// syllables.
inline std::string folded(std::string_view s) {
    std::string out = fbx::shared::wholeSyllables(s);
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
    {"print paper ink airprint cups", "Printers", "com.freebsdx.settings", "printers"},
    {"screen monitor resolution hidpi hdr vrr refresh rate hz", "Display", "com.freebsdx.settings", "display"},
    {"theme look colours", "Appearance", "com.freebsdx.settings", "appearance"},
    {"snap side by side windows split screen", "Multitasking", "com.freebsdx.settings", "multitasking"},
    {"audio speaker music", "Sound", "com.freebsdx.settings", "sound"},
    {"notices alerts cards", "Notifications", "com.freebsdx.settings", "notifications"},
    {"battery energy", "Power", "com.freebsdx.settings", "power"},
    {"password timeout", "Lock Screen", "com.freebsdx.settings", "lock"},
    {"pointer wheel trackpad click", "Mouse & Touchpad", "com.freebsdx.settings", "mouse"},
    {"typing hangul korean japanese", "Keyboard & Languages", "com.freebsdx.settings", "keyboard"},
    {"clock calendar", "Date & Time", "com.freebsdx.settings", "time"},
    {"programs", "Apps", "com.freebsdx.settings", "apps"},
    {"users people account sign in family", "Accounts", "com.freebsdx.settings", "accounts"},
    {"account picture photo avatar", "Your picture", "com.freebsdx.settings", "picture"},
    {"snap layouts maximize button super+z", "Snap layouts", "com.freebsdx.settings", "snaplayouts"},
    {"snap assist fill the rest", "Snap assist", "com.freebsdx.settings", "snapassist"},
    {"snap groups taskbar together", "Snap groups", "com.freebsdx.settings", "snapgroups"},
    {"widgets board weather taskbar button super+w", "Weather and widgets on the taskbar", "com.freebsdx.settings", "taskbarweather"},
    {"welcome setup first sign-in start again tour", "Run the welcome again", "com.freebsdx.settings", "welcome"},
    {"change password", "Your password", "com.freebsdx.settings", "password"},
    {"add user new person remove user", "Other people", "com.freebsdx.settings", "people"},
    {"privacy allow access", "App Permissions", "com.freebsdx.settings", "permissions"},
    {"disk space full free zfs", "Storage", "com.freebsdx.settings", "storage"},
    {"disability help seeing hearing", "Accessibility", "com.freebsdx.settings", "accessibility"},
    {"vnc", "Remote Desktop", "com.freebsdx.settings", "remote"},
    {"about version update computer", "System", "com.freebsdx.settings", "system"},
    {"expert firewall dns proxy services log", "Advanced", "com.freebsdx.settings", "advanced"},
    {"wireless internet password connect", "Wi-Fi", "com.freebsdx.settings", "wifi"},
    {"wireguard tunnel", "VPN", "com.freebsdx.settings", "vpn"},
    {"backlight dark bright", "Brightness", "com.freebsdx.settings", "brightness"},
    {"night light warm blue eyes", "Night Shift", "com.freebsdx.settings", "nightshift"},
    {"size zoom hidpi 200% bigger", "Display Scale", "com.freebsdx.settings", "scale"},
    {"monitor hdmi tv second external mirror duplicate extend projector", "Screens", "com.freebsdx.settings", "screens"},
    {"primary taskbar monitor", "Main screen", "com.freebsdx.settings", "mainscreen"},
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
    {"installed uninstall remove reset data storage size broken", "Installed Apps", "com.freebsdx.settings", "installed"},
    {"add new printer network wireless", "Add a Printer", "com.freebsdx.settings", "addprinter"},
    {"licence license open source copyright legal gpl mit fonts emoji", "Licences", "com.freebsdx.settings", "licences"},
    {"reset settings afresh default start over restore old undo", "Reset my settings", "com.freebsdx.settings", "resetsettings"},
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
    {"saved forget networks password", "Known Wi-Fi Networks", "com.freebsdx.settings", "savedwifi"},
    {"nas smb nfs samba windows mount", "Shared Folders", "com.freebsdx.settings", "shares"},
    {"syncthing", "Folder Sync", "com.freebsdx.settings", "sync"},
    {"srgb p3 adobe gamut color", "Colour Profile", "com.freebsdx.settings", "colourprofile"},
    {"slideshow next picture", "Changing Wallpaper", "com.freebsdx.settings", "rotate"},
    {"eq bass treble tone", "Equalizer", "com.freebsdx.settings", "equalizer"},
    {"beep chime alert", "System Sounds", "com.freebsdx.settings", "systemsounds"},
    {"schedule night do not disturb", "Quiet Hours", "com.freebsdx.settings", "quiethours"},
    {"concentrate pomodoro", "Focus", "com.freebsdx.settings", "focus"},
    {"priority exceptions do not disturb", "Apps That May Interrupt", "com.freebsdx.settings", "interrupt"},
    {"chime ping tone", "Notification Sounds", "com.freebsdx.settings", "notifsounds"},
    {"wear charge cycles", "Battery Health", "com.freebsdx.settings", "batteryhealth"},
    {"which app uses battery", "Energy by App", "com.freebsdx.settings", "energy"},
    {"swipe pinch fingers touchpad", "Gestures", "com.freebsdx.settings", "gestures"},
    {"shortcut abbreviation expand snippet", "Text Replacement", "com.freebsdx.settings", "replace"},
    {"session restore reopen", "Open Apps from Last Time", "com.freebsdx.settings", "restore"},
    {"how long usage", "Screen Time", "com.freebsdx.settings", "screentime"},
    {"parental minutes a day", "App Time Limits", "com.freebsdx.settings", "limits"},
    {"upgrade version new", "Updates", "com.freebsdx.settings", "updates"},
    {"gps where position", "Location", "com.freebsdx.settings", "location"},
    {"keychain secrets", "Saved Passwords", "com.freebsdx.settings", "keychain"},
    {"totp authenticator two factor 2fa", "One-Time Codes", "com.freebsdx.settings", "codes"},
    {"yubikey fido u2f", "Security Keys", "com.freebsdx.settings", "securitykeys"},
    {"copy restic borg", "Backups", "com.freebsdx.settings", "backups"},
    {"plugged in", "USB Devices", "com.freebsdx.settings", "usb"},
    {"joystick gamepad xbox", "Game Controllers", "com.freebsdx.settings", "gamepads"},
    {"colour blind deuteranopia protanopia grey", "Colour Filter", "com.freebsdx.settings", "colourfilter"},
    {"vnc password", "Remote Desktop Password", "com.freebsdx.settings", "remotepassword"},
    {"left right balance one ear", "Mono Audio", "com.freebsdx.settings", "mono"},
    {"backlight keys", "Keyboard Light", "com.freebsdx.settings", "keylight"},
    {"cache clean free space", "Clear Up by Itself", "com.freebsdx.settings", "clearing"},
    {"pf block ports", "Firewall", "com.freebsdx.settings", "firewall"},
    {"name server resolver 9.9.9.9", "DNS", "com.freebsdx.settings", "dns"},
    {"ads tracking hosts", "Block Advertising", "com.freebsdx.settings", "adblock"},
    {"http https squid", "Proxy", "com.freebsdx.settings", "proxy"},
    {"time server ntpd clock", "Set the Clock from the Internet", "com.freebsdx.settings", "ntp"},
    {"sshd log in from another computer", "Remote Login", "com.freebsdx.settings", "ssh"},
    {"wol magic packet", "Wake Another Computer", "com.freebsdx.settings", "wake"},
    {"daemon rc start stop", "Services", "com.freebsdx.settings", "services"},
    {"bectl zfs boot upgrade", "Boot Environments", "com.freebsdx.settings", "boots"},
    {"kld driver kldload", "Kernel Modules", "com.freebsdx.settings", "modules"},
    {"container", "Jails", "com.freebsdx.settings", "jails"},
    {"cron crontab schedule", "Timed Commands", "com.freebsdx.settings", "cron"},
    {"authorized_keys ssh", "Keys for Remote Login", "com.freebsdx.settings", "sshkeys"},
    {"variables path shell", "Environment Variables", "com.freebsdx.settings", "env"},
    {"messages errors syslog", "System Log", "com.freebsdx.settings", "log"},
    {"core dump stopped", "Crash Reports", "com.freebsdx.settings", "crashes"},
    {"failed login attempts", "Security Events", "com.freebsdx.settings", "logins"},
    {"who users", "Logged In Now", "com.freebsdx.settings", "sessions"},
    {"smart failing ssd", "Disk Health", "com.freebsdx.settings", "drives"},
    {"heat fan thermal", "Temperatures", "com.freebsdx.settings", "heat"},
    {"netstat sockets ports", "Open Connections", "com.freebsdx.settings", "connections"},
};
// The label counts more than the other words it's found by.
inline int match(std::string_view typed, const Setting& s) {
    const int by_label = match(typed, folded(s.label)), by_word = typed.size() > 1 ? match(typed, std::string_view(s.words)) : 0;
    return std::max(by_label, by_word >= 75 ? 70 : by_word == 40 ? 40 : 0);
}

}  // namespace find
