#pragma once
// Snap layouts (#38): the ways windows share a screen side by side, as Windows 11 shows
// them under a window's maximize button. The compositor places windows by these and the
// shell draws them, both from here, so a tile clicked is the place a window goes to.
// Header-only, unit-tested (snap_layouts_test.cc).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace fbx::shared::snaps {

struct Zone { float x, y, w, h; };                 // parts of the screen, 0..1
struct Rect { float x, y, w, h; };                 // logical pixels

struct Layout {
    uint8_t     count;
    Zone        zones[4];
    float       narrowest;                         // shown on a screen at least this wide
    const char* name;                              // for screen readers
};

// By number: a number is what goes between the shell and the compositor, so these keep
// their places (one added goes last).
enum : uint8_t { kHalves, kTwoThirds, kThirds, kBigLeft, kQuarters, kMiddle, kLayouts };

inline constexpr float kThird = 1.0f / 3.0f;
inline constexpr Layout kAll[kLayouts] = {
    {2, {{0, 0, 0.5f, 1}, {0.5f, 0, 0.5f, 1}}, 0, "Two halves"},
    {2, {{0, 0, 2 * kThird, 1}, {2 * kThird, 0, kThird, 1}}, 0, "Two thirds and one third"},
    {3, {{0, 0, kThird, 1}, {kThird, 0, kThird, 1}, {2 * kThird, 0, kThird, 1}}, 1500, "Three thirds"},
    {3, {{0, 0, 0.5f, 1}, {0.5f, 0, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f, 0.5f}}, 0, "A half and two quarters"},
    {4, {{0, 0, 0.5f, 0.5f}, {0.5f, 0, 0.5f, 0.5f}, {0, 0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f, 0.5f}}, 0, "Four quarters"},
    {3, {{0, 0, 0.25f, 1}, {0.25f, 0, 0.5f, 1}, {0.75f, 0, 0.25f, 1}}, 2400, "A wide middle between two narrow sides"},
};

[[nodiscard]] inline bool known(uint8_t layout, uint8_t zone) noexcept { return layout < kLayouts && zone < kAll[layout].count; }

// Those that fit a screen this wide (logical pixels), as a bit for each.
[[nodiscard]] inline uint32_t fitting(float width) noexcept {
    uint32_t bits = 0;
    for (uint8_t i = 0; i < kLayouts; ++i) if (width >= kAll[i].narrowest) bits |= 1u << i;
    return bits;
}

// Where a zone is in an area, in whole pixels: zones side by side share their edge exactly.
[[nodiscard]] inline Rect place(const Zone& z, const Rect& area) noexcept {
    const float l = std::round(area.x + z.x * area.w), r = std::round(area.x + (z.x + z.w) * area.w);
    const float t = std::round(area.y + z.y * area.h), b = std::round(area.y + (z.y + z.h) * area.h);
    return {l, t, r - l, b - t};
}

// The zones of a layout no window is in, given those that are (a bit each), first first.
[[nodiscard]] inline std::vector<uint8_t> left(uint8_t layout, uint32_t taken) {
    std::vector<uint8_t> out;
    if (layout >= kLayouts) return out;
    for (uint8_t z = 0; z < kAll[layout].count; ++z) if (!(taken & (1u << z))) out.push_back(z);
    return out;
}

// ── The panel under the maximize button ──────────────────────────────────────

inline constexpr float kTileW = 96, kTileH = 62, kGap = 10, kPad = 12, kPerRow = 3, kZoneGap = 3;

// The layouts in it, in order: those that fit.
[[nodiscard]] inline std::vector<uint8_t> shown(uint32_t bits) {
    std::vector<uint8_t> out;
    for (uint8_t i = 0; i < kLayouts; ++i) if (bits & (1u << i)) out.push_back(i);
    return out;
}

[[nodiscard]] inline Rect panelSize(size_t n) noexcept {
    const auto across = static_cast<float>(std::min<size_t>(n, static_cast<size_t>(kPerRow)));
    const auto down = static_cast<float>((n + static_cast<size_t>(kPerRow) - 1) / static_cast<size_t>(kPerRow));
    return {0, 0, 2 * kPad + across * kTileW + (across - 1) * kGap, 2 * kPad + down * kTileH + (down - 1) * kGap};
}

// The panel for n layouts under a button whose bottom middle is at ax, ay, kept on `screen`
// (above the button where there's no room below).
[[nodiscard]] inline Rect panelAt(float ax, float ay, const Rect& screen, size_t n) noexcept {
    Rect p = panelSize(n);
    p.x = std::clamp(ax - p.w * 0.5f, screen.x + 8, std::max(screen.x + 8, screen.x + screen.w - p.w - 8));
    p.y = ay + 6;
    if (p.y + p.h > screen.y + screen.h - 8) p.y = std::max(screen.y + 8, ay - 40 - p.h);
    return p;
}

// Where the i-th tile is in a panel, and a zone in a tile.
[[nodiscard]] inline Rect tileAt(const Rect& panel, size_t i) noexcept {
    const auto col = static_cast<float>(i % static_cast<size_t>(kPerRow)), row = static_cast<float>(i / static_cast<size_t>(kPerRow));
    return {panel.x + kPad + col * (kTileW + kGap), panel.y + kPad + row * (kTileH + kGap), kTileW, kTileH};
}
[[nodiscard]] inline Rect zoneIn(const Rect& tile, const Zone& z) noexcept {
    const Rect r = place(z, {tile.x, tile.y, tile.w, tile.h});
    return {r.x + kZoneGap * 0.5f, r.y + kZoneGap * 0.5f, std::max(1.0f, r.w - kZoneGap), std::max(1.0f, r.h - kZoneGap)};
}

// The layout and zone at a point in the panel, if any.
struct Spot { uint8_t layout, zone; };
[[nodiscard]] inline bool spotAt(const Rect& panel, uint32_t bits, float x, float y, Spot& out) noexcept {
    const auto list = shown(bits);
    for (size_t i = 0; i < list.size(); ++i) {
        const Rect t = tileAt(panel, i);
        if (x < t.x || y < t.y || x >= t.x + t.w || y >= t.y + t.h) continue;
        const Layout& l = kAll[list[i]];
        for (uint8_t z = 0; z < l.count; ++z) {
            const Rect r = place(l.zones[z], t);
            if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) { out = {list[i], z}; return true; }
        }
    }
    return false;
}

}  // namespace fbx::shared::snaps
