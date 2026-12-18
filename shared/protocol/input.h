#pragma once

// XBus services: keyboards, pointers, touch, input methods and shortcuts.
// Part of shared/protocol.h (review #10), which includes every part.

#include "shared/protocol/core.h"

namespace fbx::shared {

// ─── Input Method Editor (com.freebsdx.IME) ──────────────────────────────────

enum class IMEOpcode : uint32_t {
    Activate   = 0x01, // app → server: text field gained focus; payload: IMEActivateRequest
    Deactivate = 0x02, // app → server: text field lost focus (no payload)
    Context    = 0x03, // app → server: the answer to ImeQuery; payload: IMEContext
};

struct IMEContext {
    uint32_t query_;           // the question's number
    float    x_, y_, height_;  // the caret, in the window
    uint32_t selected_;        // 1: text_ is what's selected, else what's before the caret
    uint32_t bytes_;
    char     text_[232];       // UTF-8, whole characters: the end of it, if it's longer
};
static_assert(sizeof(IMEContext) == 256);

struct IMEActivateRequest {
    // 0 = passthrough (Latin / no conversion)
    // 1 = Japanese  (romaji → hiragana)
    // 2 = Chinese   (pinyin stub — reserved)
    // 3 = Korean    (stub — reserved)
    uint32_t locale_;
    uint8_t  _pad[252];
}; // 256 bytes
static_assert(sizeof(IMEActivateRequest) == 256);

// ─── Keyboard Layout ─────────────────────────────────────────────────────────
// com.freebsdx.Keymap — switch the active XKB keyboard layout for seat0.

enum class KeymapOpcode : uint32_t {
    SetLayout     = 0x01, // shell → compositor: activate layout (KeymapRequest)
    LayoutChanged = 0x02, // broadcast: compositor confirms layout change (KeymapRequest)
    GetLayout     = 0x03, // → KeymapRequest, the one there is
    GetRepeat     = 0x04, // → KeyRepeatState
    SetRepeat     = 0x05, // KeyRepeatState → KeyRepeatState, as it is then
};

// A key held down: after how long it types again, and how often then.
struct KeyRepeatState {
    uint32_t delay_ms_;
    uint32_t interval_ms_;
    uint8_t  pad_[248];
};
static_assert(sizeof(KeyRepeatState) == 256);

struct KeymapRequest {   // 256 bytes
    char layout_[16];    // XKB layout code, e.g. "us", "fr", "de", "es", "jp"
    char variant_[16];   // XKB variant, e.g. "" or "dvorak"; may be empty
    uint8_t pad_[224];
};
static_assert(sizeof(KeymapRequest) == 256);

// ─── Virtual Keyboard ──────────────────────────────────────────────────────
// com.freebsdx.VirtualKeyboard — on-screen keyboard key injection.
enum class VirtualKeyboardOpcode : uint32_t {
    InjectKey = 0x01,  // shell→server: inject a key press+release to focused surface
    Show      = 0x02,  // broadcast: show the on-screen keyboard (e.g. TextInput focused)
    Hide      = 0x03,  // broadcast: hide the on-screen keyboard
};

struct VirtualKeyInput {     // 256 bytes
    uint32_t keycode_;       // Linux KEY_* code (e.g. KEY_A=30, KEY_SPACE=57)
    uint32_t modifiers_;     // bitmask: bit0=Shift, bit1=Ctrl, bit2=Alt, bit3=CapsLock
    uint8_t  pad_[248];
};
static_assert(sizeof(VirtualKeyInput) == 256);

// ── Scroll Direction ──────────────────────────────────────────────────────────
// com.freebsdx.ScrollDir — toggle natural vs. traditional scroll direction.
// "Natural" (natural_==1): content follows finger direction (macOS-style).
// "Traditional" (natural_==0): wheel-up scrolls content down (classic).
//
// Flow:
//   1. xshell calls GetDir on connect.
//   2. SetNatural sends the desired mode; compositor updates the libinput config.
//   3. DirChanged broadcast fires after any change (own or Settings).

enum class ScrollDirOpcode : uint32_t {
    GetDir      = 0x01, // → ScrollDirState
    SetNatural  = 0x02, // ScrollDirRequest → ack + broadcast
    DirChanged  = 0x03, // broadcast: ScrollDirState
};

struct ScrollDirState {
    uint32_t natural_;  // 1 = natural scroll, 0 = traditional
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(ScrollDirState) == 256);

struct ScrollDirRequest {
    uint32_t natural_;
    uint8_t  pad_[252];
};
static_assert(sizeof(ScrollDirRequest) <= 256);

// ── Touchpad ──────────────────────────────────────────────────────────────────
// com.freebsdx.Touchpad — enable / disable the built-in touchpad.
// Compositor writes kern.evdev.input.* or synaptics(4) sysctl on FreeBSD.
//
// Flow:
//   1. xshell calls GetState on connect → TouchpadState.
//   2. User toggles → SetEnabled → compositor applies, broadcasts StateChanged.
//   3. xshell OnBroadcast StateChanged → sync QS switch.

enum class TouchpadOpcode : uint32_t {
    GetState     = 0x01, // → TouchpadState
    SetEnabled   = 0x02, // TouchpadRequest →
    StateChanged = 0x03, // broadcast → TouchpadState
};

struct TouchpadState {
    uint32_t enabled_; // 1 = touchpad active, 0 = disabled
    uint8_t  pad_[252];
};
static_assert(sizeof(TouchpadState) == 256);

struct TouchpadRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(TouchpadRequest) <= 256);

// ── Cursor Size ───────────────────────────────────────────────────────────────
// com.freebsdx.CursorSize — system cursor scale preset.
// Compositor updates the Wayland cursor theme size and broadcasts to all clients.
// size_: 0=Small (24px), 1=Medium (32px), 2=Large (48px)
//
// Flow:
//   1. xshell calls GetSize on connect → CursorSizeState.
//   2. User picks preset → SetSize → compositor reloads cursor theme, broadcasts SizeChanged.

enum class CursorSizeOpcode : uint32_t {
    GetSize      = 0x01, // → CursorSizeState
    SetSize      = 0x02, // CursorSizeRequest →
    SizeChanged  = 0x03, // broadcast → CursorSizeState
};

struct CursorSizeState {
    uint32_t size_; // 0=Small, 1=Medium, 2=Large
    uint8_t  pad_[252];
};
static_assert(sizeof(CursorSizeState) == 256);

struct CursorSizeRequest {
    uint32_t size_;
    uint8_t  pad_[252];
};
static_assert(sizeof(CursorSizeRequest) <= 256);

// ── Stylus Input ──────────────────────────────────────────────────────────────
// com.freebsdx.Stylus — pen/stylus input configuration.
// Compositor reads stylus presence via libinput; palm rejection and pressure
// curve are written to the libinput quirks file and applied immediately.
//
// Flow:
//   1. xshell calls GetState on connect → StylusState.
//   2. User toggles palm rejection or picks pressure curve → SetPalmReject /
//      SetPressure → compositor updates libinput config, broadcasts StateChanged.
//   3. Compositor broadcasts StateChanged when stylus is connected/disconnected.

enum class StylusOpcode : uint32_t {
    GetState      = 0x01, // → StylusState
    SetPalmReject = 0x02, // StylusRequest →
    SetPressure   = 0x03, // StylusRequest →
    StateChanged  = 0x04, // broadcast → StylusState
};

struct StylusState {
    uint32_t connected_;      // 1 = stylus detected (BT/USB/active digitiser)
    uint32_t palm_rejection_; // 1 = palm rejection enabled
    uint32_t pressure_curve_; // 0=Soft, 1=Normal, 2=Firm
    uint8_t  pad_[244];       // 4+4+4+244 = 256
};
static_assert(sizeof(StylusState) == 256);

struct StylusRequest {
    uint32_t palm_rejection_;
    uint32_t pressure_curve_;
    uint8_t  pad_[248];
};
static_assert(sizeof(StylusRequest) <= 256);

// ── Input Methods ─────────────────────────────────────────────────────────────
// com.freebsdx.InputMethod — IME / input method selector.
// Compositor delegates to the active input framework (fcitx5, ibus) via D-Bus.
// MethodChanged is broadcast whenever the active IM changes (e.g. user uses a
// hotkey to switch language outside xshell).
//
// Flow:
//   1. xshell calls ListMethods on connect (paged).
//   2. User clicks Switch → SetActive → compositor signals the IM framework,
//      broadcasts MethodChanged → shell re-polls.

enum class ImOpcode : uint32_t {
    ListMethods   = 0x01, // uint32_t page → ImPage
    SetActive     = 0x02, // ImSetRequest →
    MethodChanged = 0x03, // broadcast (no payload — shell re-polls)
    // The list of choices (Hanja): to the shell alone, its rows and then the list.
    ChoiceRow     = 0x04, // ImChoiceRow
    Choices       = 0x05, // ImChoices; no rows: put it away
    Choose        = 0x06, // shell → server, uint32_t row: one was clicked
    Type          = 0x07, // shell → server, ImType: typed into the app used before the shell
                          // → uint32_t, 0 if no text field there takes it
};

struct ImChoiceRow {
    uint32_t row_;
    char     text_[64];
    char     note_[188];   // what it means
};
static_assert(sizeof(ImChoiceRow) == 256);

struct ImType {
    char text_[256];
};
static_assert(sizeof(ImType) == 256);

struct ImChoices {
    uint32_t rows_;            // on this page, at most 9
    uint32_t selected_;        // row
    uint32_t page_, pages_;    // from 0
    float    x_, y_, height_;  // the caret, on the screen
    uint8_t  pad_[228];
};
static_assert(sizeof(ImChoices) == 256);

struct ImEntry {
    char     name_[40]; // e.g. "fcitx5-mozc", "ibus-hangul", "us-qwerty"
    char     lang_[16]; // BCP-47 tag, e.g. "ja", "ko", "zh-CN", "en"
    uint32_t active_;   // 1 = currently selected input method
    uint8_t  pad_[4];   // 40+16+4+4 = 64 bytes
};
static_assert(sizeof(ImEntry) == 64);

struct ImPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t count_;
    uint32_t has_more_;
    ImEntry  entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(ImPage) <= 256);

struct ImSetRequest {
    char    name_[64]; // input method name to activate
    uint8_t pad_[192];
};
static_assert(sizeof(ImSetRequest) == 256);

// ── Gesture Config ─────────────────────────────────────────────────────────
// com.freebsdx.Gesture — trackpad / touchscreen gesture configuration.

enum class GestureOpcode : uint32_t {
    GetConfig     = 0x01, // → GestureConfig
    SetConfig     = 0x02, // GestureConfig → ack
    ConfigChanged = 0x03, // broadcast: GestureConfig
};

struct GestureConfig {
    uint32_t enabled_;
    uint32_t swipe3_sensitivity_; // 0–100
    uint32_t swipe4_sensitivity_;
    uint32_t pinch_sensitivity_;
    uint32_t tap_to_click_;
    uint32_t natural_scroll_;
    uint32_t two_finger_scroll_;
    uint32_t edge_scroll_;
    uint8_t  pad_[224];           // 32+224 = 256
};
static_assert(sizeof(GestureConfig) == 256);

// ── Input Devices ──────────────────────────────────────────────────────────
// com.freebsdx.InputDevice — enumerate and configure pointer/keyboard devices.

enum class InputDeviceOpcode : uint32_t {
    ListDevices    = 0x01, // uint32_t page → InputDevicePage
    SetSensitivity = 0x02, // InputSensitivityRequest → ack
    DeviceChanged  = 0x03, // broadcast (no payload — shell re-fetches)
};

struct InputDevicePage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    uint32_t device_id_;
    uint32_t type_;          // 0=keyboard, 1=pointer, 2=touch, 3=tablet
    uint32_t sensitivity_;   // 0–100
    uint32_t accel_profile_; // 0=flat, 1=adaptive
    char     name_[64];
    char     vendor_[32];
    uint8_t  pad_[128];      // 32+64+32+128 = 256
};
static_assert(sizeof(InputDevicePage) == 256);

struct InputSensitivityRequest {
    uint32_t device_id_;
    uint32_t sensitivity_;
    uint32_t accel_profile_;
    uint8_t  pad_[244];
};
static_assert(sizeof(InputSensitivityRequest) == 256);

// ── Mouse & Pointer ───────────────────────────────────────────────────────
// com.freebsdx.Pointer — pointer speed, scroll direction, accel, tap-to-click.

enum class PointerOpcode : uint32_t {
    GetConfig    = 0x01, // no payload → PointerConfig
    SetConfig    = 0x02, // PointerConfig → ack
    ConfigChanged = 0x03, // broadcast: PointerConfig
};

struct PointerConfig {
    uint32_t speed_;          // 1–10 (pointer speed steps)
    uint32_t natural_scroll_; // 1 = natural / reversed
    uint32_t acceleration_;   // 1 = adaptive acceleration on
    uint32_t tap_to_click_;   // 1 = trackpad tap acts as click
    uint32_t touchpad_;       // (said by the compositor) 1 = the computer has one
    uint8_t  pad_[236];
};
static_assert(sizeof(PointerConfig) == 256);

// ── Game Controllers ────────────────────────────────────────────────────────
// com.freebsdx.GameController — connected gamepad/joystick management.
//
// Flow:
//   1. Shell calls ListControllers(page) → paged GameControllerPage.
//   2. User taps Calibrate → CalibrateController{controller_id_} → ack.
//   3. User taps Forget → ForgetController{controller_id_} → ack + broadcast.
//   4. Compositor broadcasts ControllerChanged on connect/disconnect
//      (no payload — shell re-fetches).

enum class GameControllerOpcode : uint32_t {
    ListControllers      = 0x01, // uint32_t page → GameControllerPage
    CalibrateController  = 0x02, // GameControllerRequest{controller_id_} → ack
    ForgetController     = 0x03, // GameControllerRequest{controller_id_} → ack
    ControllerChanged    = 0x04, // broadcast (no payload — shell re-fetches)
};

struct GameControllerPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    uint32_t controller_id_;
    uint32_t battery_pct_;   // 0–100; 0xFFFFFFFF if wired/unknown
    uint32_t connection_;    // 0=USB, 1=Bluetooth
    char     name_[64];      // e.g. "Xbox Wireless Controller"
    uint8_t  pad_[164];      // 28+64+164 = 256
};
static_assert(sizeof(GameControllerPage) == 256);

struct GameControllerRequest {
    uint32_t controller_id_;
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(GameControllerRequest) == 256);

// ── Text Replacement ────────────────────────────────────────────────────────
// com.freebsdx.TextReplacement — system-wide shortcut → phrase expansions.
//
// Flow:
//   1. Shell calls ListShortcuts(page) → paged TextReplacementPage.
//   2. User fills shortcut+phrase, taps Add → AddShortcut(TextReplacementAddRequest)
//      → ack + broadcast.
//   3. User taps Delete → DeleteShortcut(TextReplacementDeleteRequest) → ack + broadcast.
//   4. Compositor broadcasts ShortcutsChanged (no payload — shell re-fetches).

enum class TextReplacementOpcode : uint32_t {
    ListShortcuts    = 0x01, // uint32_t page → TextReplacementPage
    AddShortcut      = 0x02, // TextReplacementAddRequest → ack + broadcast
    DeleteShortcut   = 0x03, // TextReplacementDeleteRequest → ack + broadcast
    ShortcutsChanged = 0x04, // broadcast (no payload — shell re-fetches)
};

struct TextReplacementPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    char     shortcut_[32];
    char     phrase_[128];
    uint32_t entry_id_;   // stable id, used for delete
    uint8_t  pad_[76];    // 16+32+128+4+76 = 256
};
static_assert(sizeof(TextReplacementPage) == 256);

struct TextReplacementAddRequest {
    char     shortcut_[32];
    char     phrase_[128];
    uint8_t  pad_[96]; // 32+128+96 = 256
};
static_assert(sizeof(TextReplacementAddRequest) == 256);

struct TextReplacementDeleteRequest {
    uint32_t entry_id_;
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(TextReplacementDeleteRequest) == 256);

// ── Keyboard Shortcuts ───────────────────────────────────────────────────────
// com.freebsdx.KeyboardShortcuts — system shortcut bindings, each toggleable.
//
// Flow:
//   1. Shell calls ListShortcuts(page) → paged KeyShortcutPage.
//   2. User taps a row → SetShortcut(KeyShortcutRequest) → ack + broadcast
//      (flips enabled_ for that action).
//   3. Compositor broadcasts ShortcutsChanged (no payload — shell re-fetches).

enum class KeyboardShortcutOpcode : uint32_t {
    ListShortcuts    = 0x01, // uint32_t page → KeyShortcutPage
    SetShortcut      = 0x02, // KeyShortcutRequest → ack + broadcast
    ShortcutsChanged = 0x03, // broadcast (no payload — shell re-fetches)
};

struct KeyShortcutPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    char     action_[48];  // e.g. "Screenshot"
    char     binding_[16]; // e.g. "Cmd+Shift+4"
    uint32_t enabled_;     // 1 = binding active
    uint8_t  pad_[172];    // 16+48+16+4+172 = 256
};
static_assert(sizeof(KeyShortcutPage) == 256);

struct KeyShortcutRequest {
    char     action_[48];
    uint32_t enabled_;
    uint8_t  pad_[204]; // 48+4+204 = 256
};
static_assert(sizeof(KeyShortcutRequest) == 256);

}  // namespace fbx::shared
