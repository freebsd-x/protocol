#pragma once
// FreeBSD-X's own icons, as text: ICON_BELL " Alerts". They're drawn from a font built
// into xrender, so they look the same with any fonts installed, or none.
// Made from sdk/xrender/icons/icons.txt:  icon_font --header icons.txt icons.h
#include <cstdint>
#include <string>
#include <string_view>

#define ICON_CLOSE                "\U0010F800"
#define ICON_CHECK                "\U0010F801"
#define ICON_ARROW_LEFT           "\U0010F802"
#define ICON_ARROW_RIGHT          "\U0010F803"
#define ICON_ARROW_UP             "\U0010F804"
#define ICON_ARROW_DOWN           "\U0010F805"
#define ICON_SWAP                 "\U0010F806"
#define ICON_FLIP_ACROSS          "\U0010F807"
#define ICON_FLIP_OVER            "\U0010F808"
#define ICON_CHEVRON_LEFT         "\U0010F809"
#define ICON_CHEVRON_RIGHT        "\U0010F80A"
#define ICON_CHEVRON_UP           "\U0010F80B"
#define ICON_CHEVRON_DOWN         "\U0010F80C"
#define ICON_SMALL_UP             "\U0010F80D"
#define ICON_SMALL_DOWN           "\U0010F80E"
#define ICON_DOWNLOAD             "\U0010F80F"
#define ICON_UPGRADE              "\U0010F810"
#define ICON_PLAY                 "\U0010F811"
#define ICON_PAUSE                "\U0010F812"
#define ICON_PLAY_PAUSE           "\U0010F813"
#define ICON_SKIP_BACK            "\U0010F814"
#define ICON_SKIP_NEXT            "\U0010F815"
#define ICON_REWIND               "\U0010F816"
#define ICON_FORWARD              "\U0010F817"
#define ICON_STOP                 "\U0010F818"
#define ICON_DOT                  "\U0010F819"
#define ICON_RING                 "\U0010F81A"
#define ICON_RING_DOT             "\U0010F81B"
#define ICON_REFRESH              "\U0010F81C"
#define ICON_RESET                "\U0010F81D"
#define ICON_ROTATE_LEFT          "\U0010F81E"
#define ICON_ROTATE_RIGHT         "\U0010F81F"
#define ICON_REPLY                "\U0010F820"
#define ICON_SEND                 "\U0010F821"
#define ICON_MORE                 "\U0010F822"
#define ICON_MENU                 "\U0010F823"
#define ICON_EJECT                "\U0010F824"
#define ICON_POWER                "\U0010F825"
#define ICON_LOCK                 "\U0010F826"
#define ICON_KEY                  "\U0010F827"
#define ICON_SHIELD               "\U0010F828"
#define ICON_PRIVACY              "\U0010F829"
#define ICON_BLOCK                "\U0010F82A"
#define ICON_WARNING              "\U0010F82B"
#define ICON_SIREN                "\U0010F82C"
#define ICON_CRASH                "\U0010F82D"
#define ICON_TRASH                "\U0010F82E"
#define ICON_SEARCH               "\U0010F82F"
#define ICON_SETTINGS             "\U0010F830"
#define ICON_SUN                  "\U0010F831"
#define ICON_BRIGHTNESS           "\U0010F832"
#define ICON_CLOUD                "\U0010F833"
#define ICON_PARTLY_CLOUDY        "\U0010F834"
#define ICON_FAIR                 "\U0010F835"
#define ICON_RAIN                 "\U0010F836"
#define ICON_SHOWERS              "\U0010F837"
#define ICON_STORM                "\U0010F838"
#define ICON_SNOW                 "\U0010F839"
#define ICON_SNOWFLAKE            "\U0010F83A"
#define ICON_FOG                  "\U0010F83B"
#define ICON_THERMOMETER          "\U0010F83C"
#define ICON_MOON                 "\U0010F83D"
#define ICON_MOON_SMALL           "\U0010F83E"
#define ICON_SLEEP                "\U0010F83F"
#define ICON_HALF                 "\U0010F840"
#define ICON_CLOCK                "\U0010F841"
#define ICON_ALARM                "\U0010F842"
#define ICON_TIMER                "\U0010F843"
#define ICON_BELL                 "\U0010F844"
#define ICON_BELL_OFF             "\U0010F845"
#define ICON_VOLUME               "\U0010F846"
#define ICON_MUTE                 "\U0010F847"
#define ICON_MIC                  "\U0010F848"
#define ICON_CAMERA               "\U0010F849"
#define ICON_SCREENSHOT           "\U0010F84A"
#define ICON_MONITOR              "\U0010F84B"
#define ICON_REMOTE               "\U0010F84C"
#define ICON_CAST                 "\U0010F84D"
#define ICON_NETWORK              "\U0010F84E"
#define ICON_GLOBE                "\U0010F84F"
#define ICON_WIFI                 "\U0010F850"
#define ICON_WIFI_3               "\U0010F851"
#define ICON_WIFI_2               "\U0010F852"
#define ICON_WIFI_1               "\U0010F853"
#define ICON_WIRELESS             "\U0010F854"
#define ICON_BLUETOOTH            "\U0010F855"
#define ICON_HOTSPOT              "\U0010F856"
#define ICON_AIRPLANE             "\U0010F857"
#define ICON_LINK                 "\U0010F858"
#define ICON_PLUG                 "\U0010F859"
#define ICON_BATTERY              "\U0010F85A"
#define ICON_BOLT                 "\U0010F85B"
#define ICON_BALANCE              "\U0010F85C"
#define ICON_BARS                 "\U0010F85D"
#define ICON_TREND                "\U0010F85E"
#define ICON_CALCULATOR           "\U0010F85F"
#define ICON_CALENDAR             "\U0010F860"
#define ICON_CAKE                 "\U0010F861"
#define ICON_PLACE                "\U0010F862"
#define ICON_PIN                  "\U0010F863"
#define ICON_PENCIL               "\U0010F864"
#define ICON_NOTE                 "\U0010F865"
#define ICON_FILE                 "\U0010F866"
#define ICON_FOLDER               "\U0010F867"
#define ICON_FOLDER_OPEN          "\U0010F868"
#define ICON_FOLDER_PLAIN         "\U0010F869"
#define ICON_INBOX                "\U0010F86A"
#define ICON_OUTBOX               "\U0010F86B"
#define ICON_ARCHIVE              "\U0010F86C"
#define ICON_BOOKS                "\U0010F86D"
#define ICON_CLIPBOARD            "\U0010F86E"
#define ICON_PACKAGE              "\U0010F86F"
#define ICON_PERSON               "\U0010F870"
#define ICON_KEYBOARD             "\U0010F871"
#define ICON_MOUSE                "\U0010F872"
#define ICON_PRINTER              "\U0010F873"
#define ICON_GAMEPAD              "\U0010F874"
#define ICON_HEADPHONES           "\U0010F875"
#define ICON_PALETTE              "\U0010F876"
#define ICON_PICTURE              "\U0010F877"
#define ICON_WAVE                 "\U0010F878"
#define ICON_CITY                 "\U0010F879"
#define ICON_SUNSET               "\U0010F87A"
#define ICON_FLOWER               "\U0010F87B"
#define ICON_TARGET               "\U0010F87C"
#define ICON_ACCESSIBILITY        "\U0010F87D"
#define ICON_TOMATO               "\U0010F87E"
#define ICON_COFFEE               "\U0010F87F"
#define ICON_BED                  "\U0010F880"
#define ICON_STAR                 "\U0010F881"
#define ICON_STAR_EMPTY           "\U0010F882"
#define ICON_SAVE                 "\U0010F883"
#define ICON_DRIVE                "\U0010F884"
#define ICON_DISC                 "\U0010F885"
#define ICON_ROCKET               "\U0010F886"
#define ICON_TERMINAL             "\U0010F887"
#define ICON_MUSIC                "\U0010F888"
#define ICON_APPS                 "\U0010F889"
#define ICON_WINDOW               "\U0010F88A"
#define ICON_SPLIT_DOWN           "\U0010F88B"
#define ICON_SPLIT_ACROSS         "\U0010F88C"
#define ICON_BACKSPACE            "\U0010F88D"
#define ICON_INFO                 "\U0010F88E"
#define ICON_SMILE                "\U0010F88F"
#define ICON_LEAF                 "\U0010F890"
#define ICON_BULB                 "\U0010F891"
#define ICON_HEART                "\U0010F892"
#define ICON_FLAG                 "\U0010F893"
#define ICON_SPARK_1              "\U0010F894"
#define ICON_SPARK_2              "\U0010F895"
#define ICON_SPARK_3              "\U0010F896"
#define ICON_SPARK_4              "\U0010F897"
#define ICON_SPARK_5              "\U0010F898"
#define ICON_SPARK_6              "\U0010F899"
#define ICON_SPARK_7              "\U0010F89A"
#define ICON_SPARK_8              "\U0010F89B"
#define ICON_CELL                 "\U0010F89C"
#define ICON_CELL_EMPTY           "\U0010F89D"
#define ICON_PLUS                 "\U0010F89E"
#define ICON_BOOKMARK             "\U0010F89F"
#define ICON_SMALL_RIGHT          "\U0010F8A0"
#define ICON_SHIFT                "\U0010F8A1"
#define ICON_CAPS_LOCK            "\U0010F8A2"
#define ICON_ENTER                "\U0010F8A3"
#define ICON_SLIDERS              "\U0010F8A4"
#define ICON_TOUCH                "\U0010F8A5"
#define ICON_EYE                  "\U0010F8A6"
#define ICON_EYE_OFF              "\U0010F8A7"
#define ICON_FOLDER_COLOR         "\U0010F8A8"
#define ICON_FILE_COLOR           "\U0010F8A9"
#define ICON_HOME_COLOR           "\U0010F8AA"
#define ICON_TRASH_COLOR          "\U0010F8AB"
#define ICON_SNAPSHOTS_COLOR      "\U0010F8AC"
#define ICON_DRIVE_COLOR          "\U0010F8AD"
#define ICON_HOME                 "\U0010F8AE"
#define ICON_MORE_VERTICAL        "\U0010F8AF"
#define ICON_SIGNAL               "\U0010F8B0"

namespace fbx::shared {

// `sign`: the character it's drawn instead of, for where there's only text to show or say.
struct IconName { const char* icon; const char* name; const char* sign; };
inline constexpr IconName kIcons[] = {
    {"\U0010F800", "close", "✕"},
    {"\U0010F801", "check", "✓"},
    {"\U0010F802", "arrow-left", "←"},
    {"\U0010F803", "arrow-right", "→"},
    {"\U0010F804", "arrow-up", "↑"},
    {"\U0010F805", "arrow-down", "↓"},
    {"\U0010F806", "swap", "⇄"},
    {"\U0010F807", "flip-across", "↔"},
    {"\U0010F808", "flip-over", "↕"},
    {"\U0010F809", "chevron-left", "◀"},
    {"\U0010F80A", "chevron-right", "▶"},
    {"\U0010F80B", "chevron-up", "▲"},
    {"\U0010F80C", "chevron-down", "▼"},
    {"\U0010F80D", "small-up", "▴"},
    {"\U0010F80E", "small-down", "▾"},
    {"\U0010F80F", "download", "⬇"},
    {"\U0010F810", "upgrade", "⬆"},
    {"\U0010F811", "play", "▶"},
    {"\U0010F812", "pause", "⏸"},
    {"\U0010F813", "play-pause", "⏯"},
    {"\U0010F814", "skip-back", "|◀"},
    {"\U0010F815", "skip-next", "▶|"},
    {"\U0010F816", "rewind", "◀◀"},
    {"\U0010F817", "forward", "▶▶"},
    {"\U0010F818", "stop", "■"},
    {"\U0010F819", "dot", "●"},
    {"\U0010F81A", "ring", "○"},
    {"\U0010F81B", "ring-dot", "◉"},
    {"\U0010F81C", "refresh", "↻"},
    {"\U0010F81D", "reset", "↺"},
    {"\U0010F81E", "rotate-left", "⟲"},
    {"\U0010F81F", "rotate-right", "⟳"},
    {"\U0010F820", "reply", "↩"},
    {"\U0010F821", "send", "➤"},
    {"\U0010F822", "more", "⋯"},
    {"\U0010F823", "menu", "☰"},
    {"\U0010F824", "eject", "⏏"},
    {"\U0010F825", "power", "⏻"},
    {"\U0010F826", "lock", "🔒"},
    {"\U0010F827", "key", "🔑"},
    {"\U0010F828", "shield", "🛡"},
    {"\U0010F829", "privacy", "🔏"},
    {"\U0010F82A", "block", "🚫"},
    {"\U0010F82B", "warning", "⚠"},
    {"\U0010F82C", "siren", "🚨"},
    {"\U0010F82D", "crash", "💥"},
    {"\U0010F82E", "trash", "🗑"},
    {"\U0010F82F", "search", "🔍"},
    {"\U0010F830", "settings", "⚙"},
    {"\U0010F831", "sun", "☀"},
    {"\U0010F832", "brightness", "🔆"},
    {"\U0010F833", "cloud", "☁"},
    {"\U0010F834", "partly-cloudy", "⛅"},
    {"\U0010F835", "fair", "🌤"},
    {"\U0010F836", "rain", "🌧"},
    {"\U0010F837", "showers", "🌦"},
    {"\U0010F838", "storm", "⛈"},
    {"\U0010F839", "snow", "🌨"},
    {"\U0010F83A", "snowflake", "❄"},
    {"\U0010F83B", "fog", "🌫"},
    {"\U0010F83C", "thermometer", "🌡"},
    {"\U0010F83D", "moon", "🌙"},
    {"\U0010F83E", "moon-small", "☾"},
    {"\U0010F83F", "sleep", "💤"},
    {"\U0010F840", "half", "◐"},
    {"\U0010F841", "clock", "🕐"},
    {"\U0010F842", "alarm", "⏰"},
    {"\U0010F843", "timer", "⏱"},
    {"\U0010F844", "bell", "🔔"},
    {"\U0010F845", "bell-off", "🔕"},
    {"\U0010F846", "volume", "🔊"},
    {"\U0010F847", "mute", "🔇"},
    {"\U0010F848", "mic", "🎤"},
    {"\U0010F849", "camera", "📷"},
    {"\U0010F84A", "screenshot", "📸"},
    {"\U0010F84B", "monitor", "🖥"},
    {"\U0010F84C", "remote", "🖵"},
    {"\U0010F84D", "cast", "📺"},
    {"\U0010F84E", "network", "🖧"},
    {"\U0010F84F", "globe", "🌐"},
    {"\U0010F850", "wifi", "▁▃▅▇"},
    {"\U0010F851", "wifi-3", "▁▃▅"},
    {"\U0010F852", "wifi-2", "▁▃"},
    {"\U0010F853", "wifi-1", "▁"},
    {"\U0010F854", "wireless", "📶"},
    {"\U0010F855", "bluetooth", "🔵"},
    {"\U0010F856", "hotspot", "📡"},
    {"\U0010F857", "airplane", "✈"},
    {"\U0010F858", "link", "🔗"},
    {"\U0010F859", "plug", "🔌"},
    {"\U0010F85A", "battery", "🔋"},
    {"\U0010F85B", "bolt", "⚡"},
    {"\U0010F85C", "balance", "⚖"},
    {"\U0010F85D", "bars", "📊"},
    {"\U0010F85E", "trend", "📈"},
    {"\U0010F85F", "calculator", "🧮"},
    {"\U0010F860", "calendar", "📅"},
    {"\U0010F861", "cake", "🎂"},
    {"\U0010F862", "place", "📍"},
    {"\U0010F863", "pin", "📌"},
    {"\U0010F864", "pencil", "✏"},
    {"\U0010F865", "note", "📝"},
    {"\U0010F866", "file", "📄"},
    {"\U0010F867", "folder", "📁"},
    {"\U0010F868", "folder-open", "📂"},
    {"\U0010F869", "folder-plain", "🗀"},
    {"\U0010F86A", "inbox", "📥"},
    {"\U0010F86B", "outbox", "📤"},
    {"\U0010F86C", "archive", "🗄"},
    {"\U0010F86D", "books", "📚"},
    {"\U0010F86E", "clipboard", "📋"},
    {"\U0010F86F", "package", "📦"},
    {"\U0010F870", "person", "👤"},
    {"\U0010F871", "keyboard", "⌨"},
    {"\U0010F872", "mouse", "🖱"},
    {"\U0010F873", "printer", "🖨"},
    {"\U0010F874", "gamepad", "🎮"},
    {"\U0010F875", "headphones", "🎧"},
    {"\U0010F876", "palette", "🎨"},
    {"\U0010F877", "picture", "🖼"},
    {"\U0010F878", "wave", "🌊"},
    {"\U0010F879", "city", "🌆"},
    {"\U0010F87A", "sunset", "🌇"},
    {"\U0010F87B", "flower", "🌸"},
    {"\U0010F87C", "target", "🎯"},
    {"\U0010F87D", "accessibility", "♿"},
    {"\U0010F87E", "tomato", "🍅"},
    {"\U0010F87F", "coffee", "☕"},
    {"\U0010F880", "bed", "🛌"},
    {"\U0010F881", "star", "★"},
    {"\U0010F882", "star-empty", "☆"},
    {"\U0010F883", "save", "💾"},
    {"\U0010F884", "drive", "🖴"},
    {"\U0010F885", "disc", "💿"},
    {"\U0010F886", "rocket", "🚀"},
    {"\U0010F887", "terminal", "📟"},
    {"\U0010F888", "music", "♪"},
    {"\U0010F889", "apps", "▦"},
    {"\U0010F88A", "window", "📐"},
    {"\U0010F88B", "split-down", "⊟"},
    {"\U0010F88C", "split-across", "⊞"},
    {"\U0010F88D", "backspace", "⌫"},
    {"\U0010F88E", "info", "ℹ"},
    {"\U0010F88F", "smile", "🙂"},
    {"\U0010F890", "leaf", "🍃"},
    {"\U0010F891", "bulb", "💡"},
    {"\U0010F892", "heart", "♥"},
    {"\U0010F893", "flag", "⚑"},
    {"\U0010F894", "spark-1", "▁"},
    {"\U0010F895", "spark-2", "▂"},
    {"\U0010F896", "spark-3", "▃"},
    {"\U0010F897", "spark-4", "▄"},
    {"\U0010F898", "spark-5", "▅"},
    {"\U0010F899", "spark-6", "▆"},
    {"\U0010F89A", "spark-7", "▇"},
    {"\U0010F89B", "spark-8", "█"},
    {"\U0010F89C", "cell", "▓"},
    {"\U0010F89D", "cell-empty", "░"},
    {"\U0010F89E", "plus", "➕"},
    {"\U0010F89F", "bookmark", "🔖"},
    {"\U0010F8A0", "small-right", "▸"},
    {"\U0010F8A1", "shift", "⇧"},
    {"\U0010F8A2", "caps-lock", "⇪"},
    {"\U0010F8A3", "enter", "↵"},
    {"\U0010F8A4", "sliders", "🎚"},
    {"\U0010F8A5", "touch", "👆"},
    {"\U0010F8A6", "eye", "👁"},
    {"\U0010F8A7", "eye-off", "⊘"},
    {"\U0010F8A8", "folder-color", "📁"},
    {"\U0010F8A9", "file-color", "📄"},
    {"\U0010F8AA", "home-color", "🏠"},
    {"\U0010F8AB", "trash-color", "🗑"},
    {"\U0010F8AC", "snapshots-color", "🗂"},
    {"\U0010F8AD", "drive-color", "🖴"},
    {"\U0010F8AE", "home", "⌂"},
    {"\U0010F8AF", "more-vertical", "⋮"},
    {"\U0010F8B0", "signal", "📶"},
};

// An icon at a level below its top (U+10FC00 on), and its icon's sign.
inline constexpr IconName kIconLevels[] = {
    {"\U0010FC00", "volume", "🔊"},
    {"\U0010FC01", "volume", "🔊"},
    {"\U0010FC02", "wifi", "▁▃▅▇"},
    {"\U0010FC03", "wifi", "▁▃▅▇"},
    {"\U0010FC04", "wifi", "▁▃▅▇"},
    {"\U0010FC05", "battery", "🔋"},
    {"\U0010FC06", "battery", "🔋"},
    {"\U0010FC07", "battery", "🔋"},
    {"\U0010FC08", "signal", "📶"},
    {"\U0010FC09", "signal", "📶"},
    {"\U0010FC0A", "signal", "📶"},
    {"\U0010FC0B", "signal", "📶"},
};

// An icon that shows a value (0 to 1: Wi-Fi's strength, the volume, the battery) at that
// value: its parts lit up to there, the rest fainter. Any other icon is as it is.
[[nodiscard]] inline std::string iconAt(std::string_view icon, double value) {
    if (icon == "\U0010F846") {   // volume
        if (value < 0.01) return "\U0010FC00";
        if (value < 0.5) return "\U0010FC01";
    }
    if (icon == "\U0010F850") {   // wifi
        if (value < 0.3) return "\U0010FC02";
        if (value < 0.6) return "\U0010FC03";
        if (value < 0.9) return "\U0010FC04";
    }
    if (icon == "\U0010F85A") {   // battery
        if (value < 0.15) return "\U0010FC05";
        if (value < 0.5) return "\U0010FC06";
        if (value < 0.85) return "\U0010FC07";
    }
    if (icon == "\U0010F8B0") {   // signal
        if (value < 0.2) return "\U0010FC08";
        if (value < 0.45) return "\U0010FC09";
        if (value < 0.7) return "\U0010FC0A";
        if (value < 0.95) return "\U0010FC0B";
    }
    return std::string(icon);
}

// Text with its icons' signs in their places.
[[nodiscard]] inline std::string withSigns(std::string_view text) {
    std::string out;
    for (size_t i = 0; i < text.size();) {
        // U+10F800..U+10FFFF: F4 8F A0..BF 80..BF
        if (i + 3 < text.size() && text[i] == '\xF4' && text[i + 1] == '\x8F') {
            const size_t n = (static_cast<unsigned char>(text[i + 2]) - 0xA0u) * 64u + (static_cast<unsigned char>(text[i + 3]) - 0x80u);
            if (n < sizeof(kIcons) / sizeof(kIcons[0])) { out += kIcons[n].sign; i += 4; continue; }
            if (n >= 1024 && n - 1024 < sizeof(kIconLevels) / sizeof(kIconLevels[0])) { out += kIconLevels[n - 1024].sign; i += 4; continue; }
        }
        out += text[i++];
    }
    return out;
}

}  // namespace fbx::shared
