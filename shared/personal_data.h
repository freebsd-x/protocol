#pragma once
// The user's notes, events and contacts: what they are made of, when a repeating
// event happens, and how they are written as text. That text is both what's on disk
// (~/.freebsdx/notes/, calendar, contacts) and what the apps and the services hand
// each other in shared memory, where a fixed 256-byte message is too small.
//
//   +                     a record begins
//   title=Pay the rent    its fields, in any order; "\n", "\r" and "\\" in values
//   phone=Work|02 123     (a field can come more than once)
//
// A field this version doesn't know is kept and written back.

#include <algorithm>
#include <charconv>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fbx::shared::personal {

// ── The text format ─────────────────────────────────────────────────────────

using Fields = std::vector<std::pair<std::string, std::string>>;

inline std::string writeRecords(const std::vector<Fields>& records) {
    std::string out;
    for (const Fields& f : records) {
        out += "+\n";
        for (const auto& [key, value] : f) {
            out += key;
            out += '=';
            for (const char c : value) {
                if (c == '\n') out += "\\n";
                else if (c == '\r') out += "\\r";
                else if (c == '\\') out += "\\\\";
                else if (c != '\0') out += c;
            }
            out += '\n';
        }
    }
    return out;
}

inline std::vector<Fields> readRecords(std::string_view text) {
    std::vector<Fields> out;
    while (!text.empty()) {
        const size_t nl = text.find('\n');
        const std::string_view line = text.substr(0, nl);
        text.remove_prefix(nl == std::string_view::npos ? text.size() : nl + 1);
        if (line == "+") { out.emplace_back(); continue; }
        const size_t eq = line.find('=');
        if (out.empty() || line.empty() || line[0] == '#' || eq == std::string_view::npos) continue;
        std::string value;
        value.reserve(line.size() - eq);
        for (size_t i = eq + 1; i < line.size(); ++i) {
            if (line[i] != '\\' || i + 1 == line.size()) { value += line[i]; continue; }
            const char c = line[++i];
            value += c == 'n' ? '\n' : c == 'r' ? '\r' : c;
        }
        out.back().emplace_back(std::string(line.substr(0, eq)), std::move(value));
    }
    return out;
}

inline bool toInt(std::string_view s, long long& out) {
    const auto r = std::from_chars(s.data(), s.data() + s.size(), out);
    return r.ec == std::errc{} && r.ptr == s.data() + s.size() && !s.empty();
}
inline long long intOr(std::string_view s, long long lowest, long long highest, long long otherwise) {
    long long v = 0;
    return toInt(s, v) && v >= lowest && v <= highest ? v : otherwise;
}

// At most `most` bytes of it, not cutting a character in half.
inline std::string cut(std::string_view s, size_t most) {
    if (s.size() <= most) return std::string(s);
    while (most > 0 && (static_cast<unsigned char>(s[most]) & 0xC0) == 0x80) --most;
    return std::string(s.substr(0, most));
}
// A file's name in at most `most` bytes, with its ending: "A long… name.pdf" stays a PDF.
inline std::string cutName(std::string_view name, size_t most) {
    if (name.size() <= most) return std::string(name);
    const size_t dot = name.rfind('.');
    const std::string_view end = dot != std::string_view::npos && dot > 0 && name.size() - dot <= 12 && name.size() - dot < most ? name.substr(dot) : std::string_view{};
    return cut(name.substr(0, name.size() - end.size()), most - end.size()) + std::string(end);
}
// Where a save window starts ("/home/me/Pictures", "notes.txt" or "/home/me//notes.txt"), in at
// most `most` bytes. The name is shortened; a folder is whole or, with no room for it, left out.
inline std::string cutSaveStart(std::string_view start, size_t most) {
    if (start.size() <= most) return std::string(start);
    if (!start.starts_with('/')) return cutName(start, most);
    const size_t at = start.find("//");
    if (at == std::string_view::npos) return {};
    const std::string_view name = start.substr(at + 2);
    if (at + 2 + std::min<size_t>(name.size(), 60) > most) return cutName(name, most);
    return std::string(start.substr(0, at + 2)) + cutName(name, most - at - 2);
}
// For a char array in a message: cut to fit, always ended.
template <size_t N>
void put(char (&to)[N], std::string_view s) {
    const std::string fits = cut(s.substr(0, s.find('\0')), N - 1);
    std::fill(to, to + N, '\0');
    std::copy(fits.begin(), fits.end(), to);
}

// ── Days ────────────────────────────────────────────────────────────────────
// A day is the number of days since 1970-01-01, which makes "a week later" a sum.

inline constexpr int kNoDay = INT_MIN;

struct Date { int year = 1970, month = 1, day = 1; };

inline bool leapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
inline int daysIn(int year, int month) {
    static constexpr int kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return month == 2 && leapYear(year) ? 29 : kDays[month - 1];
}
inline bool validDate(int y, int m, int d) { return y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= daysIn(y, m); }

inline int dayOf(int y, int m, int d) {
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const int yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
inline Date dateOf(int day) {
    const int z = day + 719468, era = (z >= 0 ? z : z - 146096) / 146097;
    const int doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    const int m = mp + (mp < 10 ? 3 : -9);
    return {yoe + era * 400 + (m <= 2), m, doy - (153 * mp + 2) / 5 + 1};
}
inline int weekdayOf(int day) { return ((day + 4) % 7 + 7) % 7; }      // 0 = Sunday

inline std::string dayText(int day) {
    const Date d = dateOf(day);
    char b[16];
    std::snprintf(b, sizeof(b), "%04d-%02d-%02d", d.year, d.month, d.day);
    return b;
}
inline int dayFrom(std::string_view s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return kNoDay;
    const auto y = intOr(s.substr(0, 4), 1, 9999, 0), m = intOr(s.substr(5, 2), 1, 12, 0), d = intOr(s.substr(8, 2), 1, 31, 0);
    return validDate(static_cast<int>(y), static_cast<int>(m), static_cast<int>(d))
               ? dayOf(static_cast<int>(y), static_cast<int>(m), static_cast<int>(d)) : kNoDay;
}

// ── Notes ───────────────────────────────────────────────────────────────────

inline constexpr size_t kMostTitle = 500, kMostNote = 1024 * 1024;

struct Note {
    uint32_t id = 0, created = 0, modified = 0;
    bool pinned = false;
    uint8_t color = 0;                     // 0–4
    std::string title, body;
    Fields other;
};

inline Fields fieldsOf(const Note& n) {
    Fields f{{"id", std::to_string(n.id)}, {"created", std::to_string(n.created)}, {"modified", std::to_string(n.modified)},
             {"pinned", n.pinned ? "1" : "0"}, {"color", std::to_string(n.color)}, {"title", n.title}, {"body", n.body}};
    f.insert(f.end(), n.other.begin(), n.other.end());
    return f;
}
inline Note noteFrom(const Fields& fields) {
    Note n;
    for (const auto& [k, v] : fields) {
        if (k == "id") n.id = static_cast<uint32_t>(intOr(v, 0, UINT32_MAX, 0));
        else if (k == "created") n.created = static_cast<uint32_t>(intOr(v, 0, UINT32_MAX, 0));
        else if (k == "modified") n.modified = static_cast<uint32_t>(intOr(v, 0, UINT32_MAX, 0));
        else if (k == "pinned") n.pinned = v == "1";
        else if (k == "color") n.color = static_cast<uint8_t>(intOr(v, 0, 4, 0));
        else if (k == "title") n.title = cut(v, kMostTitle);
        else if (k == "body") n.body = cut(v, kMostNote);
        else n.other.emplace_back(k, v);
    }
    return n;
}

// ── Events ──────────────────────────────────────────────────────────────────

enum class Repeat : uint8_t { Never, Daily, Weekly, Monthly, Yearly };

inline constexpr size_t kMostPlace = 1000, kMostDescription = 64 * 1024;
inline constexpr int kMostReminder = 4 * 7 * 24 * 60;       // four weeks, in minutes

struct Event {
    uint32_t id = 0;
    std::string uid;                       // the same event again, in a calendar file
    int day = 0;                           // the (first) day
    int start = 9 * 60, end = 10 * 60;     // minutes into it; end < start: the next day
    bool all_day = false;
    int reminder = 0;                      // minutes before; 0 = none (unless remind_at_start)
    bool remind_at_start = false;          // a reminder as it starts (reminder is then 0)
    bool by_assistant = false;             // the Assistant added it (only the compositor says)
    std::string title, place, notes;

    Repeat repeat = Repeat::Never;
    int every = 1;                         // 2 = every other day, week, …
    uint8_t weekdays = 0;                  // weekly: bit 0 = Sunday …; 0 = the first day's
    int nth = 0;                           // monthly: the first day's weekday, the 1st–5th or
                                           // (-1) last in the month; 0 = its day of the month
    int week_from = 1;                     // weekly: the weekday its weeks begin on (0 = Sunday), which
                                           // decides the days of "every other week"
    int until = kNoDay;                    // the last day it may happen on
    std::vector<int> skipped;              // the days it doesn't after all, in order

    bool birthday = false;                 // from a contact: shown, not changed here
    Fields other;
};

inline Fields fieldsOf(const Event& e) {
    Fields f{{"id", std::to_string(e.id)}, {"day", dayText(e.day)}, {"start", std::to_string(e.start)}, {"end", std::to_string(e.end)},
             {"title", e.title}};
    const auto add = [&f](const char* k, std::string v) { f.emplace_back(k, std::move(v)); };
    if (!e.uid.empty()) add("uid", e.uid);
    if (e.all_day) add("all-day", "1");
    if (e.reminder) add("reminder", std::to_string(e.reminder));
    if (e.remind_at_start) add("remind-at-start", "1");
    if (e.by_assistant) add("by-assistant", "1");
    if (!e.place.empty()) add("place", e.place);
    if (!e.notes.empty()) add("notes", e.notes);
    if (e.repeat != Repeat::Never) {
        static constexpr const char* kNames[] = {"", "daily", "weekly", "monthly", "yearly"};
        add("repeat", kNames[static_cast<int>(e.repeat)]);
        if (e.every != 1) add("every", std::to_string(e.every));
        if (e.weekdays) add("weekdays", std::to_string(e.weekdays));
        if (e.week_from != 1) add("week-from", std::to_string(e.week_from));
        if (e.nth) add("nth", std::to_string(e.nth));
        if (e.until != kNoDay) add("until", dayText(e.until));
        for (const int d : e.skipped) add("skip", dayText(d));
    }
    if (e.birthday) add("birthday", "1");
    f.insert(f.end(), e.other.begin(), e.other.end());
    return f;
}
// It gives a notice: some minutes before it starts, or as it does.
inline bool reminds(const Event& e) { return e.reminder > 0 || e.remind_at_start; }

// (An event with day == kNoDay isn't one.)
inline Event eventFrom(const Fields& fields) {
    Event e;
    e.day = kNoDay;
    for (const auto& [k, v] : fields) {
        const auto num = [&v = v](long long lo, long long hi, long long other) { return static_cast<int>(intOr(v, lo, hi, other)); };
        if (k == "id") e.id = static_cast<uint32_t>(intOr(v, 0, UINT32_MAX, 0));
        else if (k == "uid") e.uid = cut(v, 300);
        else if (k == "day") e.day = dayFrom(v);
        else if (k == "start") e.start = num(0, 1439, 0);
        else if (k == "end") e.end = num(0, 1439, 0);
        else if (k == "all-day") e.all_day = v == "1";
        else if (k == "reminder") e.reminder = num(0, kMostReminder, 0);
        else if (k == "remind-at-start") e.remind_at_start = v == "1";
        else if (k == "by-assistant") e.by_assistant = v == "1";
        else if (k == "title") e.title = cut(v, kMostTitle);
        else if (k == "place") e.place = cut(v, kMostPlace);
        else if (k == "notes") e.notes = cut(v, kMostDescription);
        else if (k == "repeat")
            e.repeat = v == "daily" ? Repeat::Daily : v == "weekly" ? Repeat::Weekly : v == "monthly" ? Repeat::Monthly
                     : v == "yearly" ? Repeat::Yearly : Repeat::Never;
        else if (k == "every") e.every = num(1, 1000, 1);
        else if (k == "weekdays") e.weekdays = static_cast<uint8_t>(num(0, 127, 0));
        else if (k == "nth") e.nth = num(-1, 5, 0);
        else if (k == "week-from") e.week_from = num(0, 6, 1);
        else if (k == "until") e.until = dayFrom(v);
        else if (k == "skip") { if (const int d = dayFrom(v); d != kNoDay) e.skipped.push_back(d); }
        else if (k == "birthday") e.birthday = v == "1";
        else e.other.emplace_back(k, v);
    }
    std::sort(e.skipped.begin(), e.skipped.end());
    return e;
}

// The days it happens on, from..to (both included), in order. With `all`, the skipped too.
inline std::vector<int> occurrences(const Event& e, int from, int to, bool all = false) {
    std::vector<int> out;
    if (e.repeat != Repeat::Never && e.until != kNoDay) to = std::min(to, e.until);
    const auto add = [&](int d) {
        if (d < e.day || d < from || d > to) return;
        if (all || !std::binary_search(e.skipped.begin(), e.skipped.end(), d)) out.push_back(d);
    };
    const int every = std::max(1, e.every);
    if (to < e.day || to < from) return out;
    const int first = std::max(from, e.day);
    const Date start = dateOf(e.day);
    switch (e.repeat) {
    case Repeat::Never:
        add(e.day);
        break;
    case Repeat::Daily:
        for (int d = first + (every - (first - e.day) % every) % every; d <= to; d += every) add(d);
        break;
    case Repeat::Weekly: {
        // (Weeks begin on Monday, as in calendar files that don't say: it matters for "every other week".)
        const auto begins = [&e](int d) { return d - (weekdayOf(d) + 7 - e.week_from) % 7; };
        const uint8_t on = e.weekdays ? e.weekdays : static_cast<uint8_t>(1u << weekdayOf(e.day));
        const int step = 7 * every, begin = begins(e.day);
        for (int week = begin + (begins(first) - begin) / step * step; week <= to; week += step)
            for (int i = 0; i < 7; ++i)
                if (on >> weekdayOf(week + i) & 1) add(week + i);
        break;
    }
    case Repeat::Monthly: {
        const Date a = dateOf(first), z = dateOf(to);
        const int begin = start.year * 12 + start.month - 1, last = z.year * 12 + z.month - 1;
        for (int m = begin + (a.year * 12 + a.month - 1 - begin) / every * every; m <= last; m += every) {
            const int y = m / 12, mo = m % 12 + 1, days = daysIn(y, mo);
            int d = start.day;                          // (no 31st in a short month: not that month)
            if (e.nth > 0) d = 1 + (weekdayOf(e.day) - weekdayOf(dayOf(y, mo, 1)) + 7) % 7 + 7 * (e.nth - 1);
            else if (e.nth < 0) d = days - (weekdayOf(dayOf(y, mo, days)) - weekdayOf(e.day) + 7) % 7;
            if (d <= days) add(dayOf(y, mo, d));
        }
        break;
    }
    case Repeat::Yearly:
        for (int y = start.year + (dateOf(first).year - start.year) / every * every; y <= dateOf(to).year; y += every) {
            if (validDate(y, start.month, start.day)) add(dayOf(y, start.month, start.day));
            // Nobody's birthday is missing three years out of four.
            else if (e.birthday) add(dayOf(y, start.month, start.day - 1));
        }
        break;
    }
    return out;
}

// The day of the count-th time (skipped ones count), for "10 times"; kNoDay if that's beyond 200 years.
inline int dayOfCount(Event e, int count) {
    e.until = kNoDay;
    for (int from = e.day, years = 0; years < 200; ++years, from += 366) {
        const auto some = occurrences(e, from, from + 365, true);
        if (static_cast<int>(some.size()) >= count) return some[static_cast<size_t>(count - 1)];
        count -= static_cast<int>(some.size());
    }
    return kNoDay;
}

// "Every 2 weeks on Mon and Wed, until 2027-01-31"; "" if it doesn't repeat.
inline std::string repeatText(const Event& e) {
    if (e.repeat == Repeat::Never) return {};
    static constexpr const char* kDay[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static constexpr const char* kUnit[] = {"", "day", "week", "month", "year"};
    std::string s = e.every > 1 ? "Every " + std::to_string(e.every) + " " + kUnit[static_cast<int>(e.repeat)] + "s"
                                : std::string("Every ") + kUnit[static_cast<int>(e.repeat)];
    if (e.repeat == Repeat::Weekly && e.weekdays) {
        std::vector<std::string> on;
        for (int i = 1; i <= 7; ++i) if (e.weekdays >> (i % 7) & 1) on.emplace_back(kDay[i % 7]);
        for (size_t i = 0; i < on.size(); ++i) s += (i == 0 ? " on " : i + 1 == on.size() ? " and " : ", ") + on[i];
    }
    if (e.repeat == Repeat::Monthly && e.nth) {
        static constexpr const char* kNth[] = {"last", "", "first", "second", "third", "fourth", "fifth"};
        s += std::string(" on the ") + kNth[e.nth + 1] + " " + kDay[weekdayOf(e.day)];
    }
    if (e.until != kNoDay) s += ", until " + dayText(e.until);
    return s;
}

// The whole series now begins `by` days later (or, less than 0, earlier).
inline void moveSeries(Event& e, int by) {
    e.day += by;
    for (int& d : e.skipped) d += by;
    if (e.weekdays) {
        const int r = (by % 7 + 7) % 7;
        e.weekdays = static_cast<uint8_t>((e.weekdays << r | e.weekdays >> (7 - r)) & 127);
        if (e.every > 1) e.week_from = (e.week_from + r) % 7;      // (with its days, or two of them part)
    }
    // (The last in the month, moved to a day that isn't: the 4th, not one a week after where it was put.)
    if (const Date d = dateOf(e.day); e.nth > 0 || (e.nth < 0 && d.day + 7 <= daysIn(d.year, d.month))) e.nth = (d.day - 1) / 7 + 1;
}

// ── Contacts ────────────────────────────────────────────────────────────────

// A Korean, Chinese or Japanese name: all of it Hangul, kana or Han.
inline bool eastern(std::string_view s) {
    if (s.empty() || s.size() % 3) return false;
    for (size_t i = 0; i < s.size(); i += 3) {
        const auto at = [&](size_t k) { return static_cast<uint32_t>(static_cast<unsigned char>(s[i + k])); };
        if ((at(0) & 0xF0) != 0xE0 || (at(1) & 0xC0) != 0x80 || (at(2) & 0xC0) != 0x80) return false;
        const uint32_t c = (at(0) & 0x0F) << 12 | (at(1) & 0x3F) << 6 | (at(2) & 0x3F);
        if (!((c >= 0xAC00 && c <= 0xD7A3) || (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3400 && c <= 0x4DBF) || (c >= 0x3041 && c <= 0x30FF))) return false;
    }
    return true;
}
// Both, as they're said: "Ann Lee", but 홍길동, the family's name first and without a space.
inline std::string fullName(const std::string& first, const std::string& last) {
    if (first.empty() || last.empty()) return first + last;
    return eastern(first) && eastern(last) ? last + first : first + " " + last;
}

struct Contact {
    uint32_t id = 0;
    std::string uid;
    std::string first, last, organization, address, notes;
    using Labelled = std::pair<std::string, std::string>;    // "Work", "02 123 4567"
    std::vector<Labelled> phones, emails;
    int birth_year = 0, birth_month = 0, birth_day = 0;      // the year 0: not known; the month 0: none
    Fields other;

    [[nodiscard]] std::string name() const {
        std::string n = fullName(first, last);
        if (n.empty()) n = !organization.empty() ? organization : !emails.empty() ? emails[0].second : !phones.empty() ? phones[0].second : "";
        return n;
    }
};

inline constexpr size_t kMostName = 200, kMostValue = 320, kMostValues = 50;

// "1985-03-02", or "--03-02" without the year; "" for none.
inline std::string birthdayText(const Contact& c) {
    if (!c.birth_month) return {};
    char b[16];
    if (c.birth_year) std::snprintf(b, sizeof(b), "%04d-%02d-%02d", c.birth_year, c.birth_month, c.birth_day);
    else std::snprintf(b, sizeof(b), "--%02d-%02d", c.birth_month, c.birth_day);
    return b;
}
// Also "03-02", "19850302" and "--0302". False, and nothing changed, if it's no date.
inline bool setBirthday(Contact& c, std::string_view s) {
    std::string digits;
    for (const char ch : s) {
        if (ch >= '0' && ch <= '9') digits += ch;
        else if (ch != '-' && ch != '.' && ch != '/' && ch != ' ') return false;
    }
    if (digits.empty()) { c.birth_year = c.birth_month = c.birth_day = 0; return s.empty(); }
    if (digits.size() != 8 && digits.size() != 4) return false;
    const bool has_year = digits.size() == 8;
    const std::string_view d = digits;
    const int y = has_year ? static_cast<int>(intOr(d.substr(0, 4), 1, 9999, 0)) : 2000;
    const int m = static_cast<int>(intOr(d.substr(d.size() - 4, 2), 1, 12, 0)), day = static_cast<int>(intOr(d.substr(d.size() - 2), 1, 31, 0));
    if (!validDate(y, m, day)) return false;
    c.birth_year = has_year ? y : 0;
    c.birth_month = m;
    c.birth_day = day;
    return true;
}

inline Fields fieldsOf(const Contact& c) {
    Fields f{{"id", std::to_string(c.id)}};
    const auto add = [&f](const char* k, const std::string& v) { if (!v.empty()) f.emplace_back(k, v); };
    add("uid", c.uid);
    add("first", c.first);
    add("last", c.last);
    for (const auto& [label, v] : c.phones) add("phone", label + "|" + v);
    for (const auto& [label, v] : c.emails) add("email", label + "|" + v);
    add("organization", c.organization);
    add("address", c.address);
    add("birthday", birthdayText(c));
    add("notes", c.notes);
    f.insert(f.end(), c.other.begin(), c.other.end());
    return f;
}
inline Contact contactFrom(const Fields& fields) {
    Contact c;
    const auto labelled = [](std::vector<Contact::Labelled>& to, const std::string& v) {
        const size_t bar = v.find('|');
        std::string label = bar == std::string::npos ? "" : v.substr(0, bar), value = v.substr(bar == std::string::npos ? 0 : bar + 1);
        if (!value.empty() && to.size() < kMostValues) to.emplace_back(cut(label, 40), cut(value, kMostValue));
    };
    for (const auto& [k, v] : fields) {
        if (k == "id") c.id = static_cast<uint32_t>(intOr(v, 0, UINT32_MAX, 0));
        else if (k == "uid") c.uid = cut(v, 300);
        else if (k == "first") c.first = cut(v, kMostName);
        else if (k == "last") c.last = cut(v, kMostName);
        else if (k == "phone") labelled(c.phones, v);
        else if (k == "email") labelled(c.emails, v);
        else if (k == "organization") c.organization = cut(v, kMostName);
        else if (k == "address") c.address = cut(v, kMostPlace);
        else if (k == "birthday") setBirthday(c, v);
        else if (k == "notes") c.notes = cut(v, kMostDescription);
        else c.other.emplace_back(k, v);
    }
    return c;
}

// Many of one kind, as text and back.
template <typename T>
std::string writeAll(const std::vector<T>& all) {
    std::vector<Fields> f;
    f.reserve(all.size());
    for (const T& x : all) f.push_back(fieldsOf(x));
    return writeRecords(f);
}

}  // namespace fbx::shared::personal
