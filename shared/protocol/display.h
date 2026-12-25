#pragma once

// XBus services: displays, colour, brightness, screenshots and casting.
// Part of shared/protocol.h (review #10), which includes every part.

#include "shared/protocol/core.h"

namespace fbx::shared {

// ── Display / Multi-Monitor Service ─────────────────────────────────────────

enum class DisplayOpcode : uint32_t {
    QueryOutputs       = 0x01, // request→response: list all physical outputs
    GetWindowOutput    = 0x02, // request→response: query which output a surface is on
    MoveWindowToOutput = 0x03, // request (no response): move surface to another output
    OutputChanged      = 0x04, // server→client broadcast: topology has changed
    SetOutputScale     = 0x05, // request (no response): set HiDPI scale for an output
    SetVrrEnabled      = 0x06, // request (no response): enable/disable VRR on an output
    QueryVrrCapable    = 0x07, // request→response: query VRR capability for an output
    SetHdrEnabled      = 0x08, // request (no response): enable/disable HDR on an output
    QueryHdrCapable    = 0x09, // request→response: query HDR capability for an output
};

// Describes one physical output (fits 4 of these inside XBusMessage.payload_).
struct DisplayOutputInfo {
    uint32_t index_;        // 0-based
    uint32_t width_;        // logical pixels (physical / scale)
    uint32_t height_;       // logical pixels (physical / scale)
    uint32_t refresh_hz_;   // e.g. 60
    float    x_offset_;     // global canvas x start position (logical)
    float    scale_;        // HiDPI scale factor: 1.0, 1.5, 2.0
    uint32_t vrr_capable_;  // 1 if display supports VRR (FreeSync/G-Sync/AdaptiveSync)
    uint32_t vrr_enabled_;  // 1 if VRR is currently active on this output
    uint32_t hdr_capable_;  // 1 if display supports HDR (HDR_OUTPUT_METADATA connector property)
    uint32_t hdr_enabled_;  // 1 if HDR is currently active on this output
    char     name_[8];      // e.g. "Output-0"
};

struct DisplayScaleRequest {
    uint32_t output_idx_; // 0-based output index
    float    scale_;      // new scale factor (1.0, 1.5, or 2.0)
};

struct DisplayVrrRequest {
    uint32_t output_idx_; // 0-based output index
    uint32_t enabled_;    // 1 = enable VRR, 0 = disable
};

struct DisplayVrrCapability {
    uint32_t output_idx_; // 0-based output index
    uint32_t capable_;    // 1 = hardware supports VRR
    uint32_t enabled_;    // 1 = VRR currently active
};
static_assert(sizeof(DisplayVrrCapability) <= 256);

struct DisplayHdrRequest {
    uint32_t output_idx_;    // 0-based output index
    uint32_t enabled_;       // 1 = enable HDR, 0 = disable
    uint32_t max_luminance_; // peak luminance in nits (e.g. 1000); 0 = use default (1000)
    uint32_t padding_[61];   // pad to 256 bytes
};
static_assert(sizeof(DisplayHdrRequest) <= 256);

struct DisplayHdrCapability {
    uint32_t output_idx_;    // 0-based output index
    uint32_t capable_;       // 1 = hardware supports HDR_OUTPUT_METADATA
    uint32_t enabled_;       // 1 = HDR currently active
    uint32_t max_luminance_; // current max_luminance setting (nits)
};
static_assert(sizeof(DisplayHdrCapability) <= 256);

struct DisplayOutputList {
    uint32_t count_;
    DisplayOutputInfo outputs_[4]; // max 4 outputs; fits ≤ 256
};
static_assert(sizeof(DisplayOutputList) <= 256);

struct DisplayMoveRequest {
    uint32_t surface_id_;
    uint32_t output_idx_;
};

struct DisplayWindowInfo {
    uint32_t output_idx_;
    uint32_t output_width_;
    uint32_t output_height_;
    float    x_offset_;
};

// ─── Night Light (com.freebsdx.NightLight) ───────────────────────────────────
// Reduces blue-light emission by shifting display colour temperature.
// Temperature range: 2700 K (very warm) – 6500 K (neutral/cool).
//
// Flow:
//   1. xshell calls GetState on connect to populate toggle + slider.
//   2. SetEnabled / SetTemperature / SetSchedule take effect immediately.
//   3. StateChanged is broadcast whenever the compositor changes mode
//      (e.g. schedule triggers at sunset/sunrise).

enum class NightLightOpcode : uint32_t {
    GetState        = 0x01, // → NightLightState
    SetEnabled      = 0x02, // payload: NightLightEnableRequest (no response)
    SetTemperature  = 0x03, // payload: NightLightTempRequest   (no response)
    SetSchedule     = 0x04, // payload: NightLightScheduleRequest (no response)
    StateChanged    = 0x05, // broadcast: NightLightState
};

struct NightLightState {
    uint32_t enabled_;          // 1 = filter active
    uint32_t temperature_k_;    // current colour temperature in Kelvin (2700–6500)
    uint32_t schedule_enabled_; // 1 = auto on/off by schedule
    char     from_time_[6];     // "HH:MM\0"
    char     to_time_[6];       // "HH:MM\0"
    uint8_t  pad_[232];
};
static_assert(sizeof(NightLightState) == 256);

struct NightLightEnableRequest {
    uint32_t enabled_; // 1 = on, 0 = off
    uint8_t  pad_[252];
};
static_assert(sizeof(NightLightEnableRequest) <= 256);

struct NightLightTempRequest {
    uint32_t temperature_k_; // 2700–6500
    uint8_t  pad_[252];
};
static_assert(sizeof(NightLightTempRequest) <= 256);

struct NightLightScheduleRequest {
    uint32_t enabled_;    // 1 = schedule active
    char     from_time_[6]; // "HH:MM\0"
    char     to_time_[6];   // "HH:MM\0"
    uint8_t  pad_[238];
};
static_assert(sizeof(NightLightScheduleRequest) <= 256);

// ─── Focus Mode (com.freebsdx.FocusMode) ─────────────────────────────────────
// Session-based focus mode: dims non-allowed app windows at the compositor
// level and suppresses notification popups for the session duration.
// Distinct from DND (notification-only) and the Pomodoro timer (timer-only).
//
// Flow:
//   1. xshell calls GetState on connect.
//   2. Start begins a session; Stop ends it early.
//   3. StateChanged is broadcast every 60 s (remaining time update) and on
//      Start/Stop.

enum class FocusModeCategory : uint32_t {
    Work     = 0,
    Personal = 1,
    All      = 2,
};

enum class FocusModeOpcode : uint32_t {
    GetState     = 0x01, // → FocusModeState
    Start        = 0x02, // payload: FocusStartRequest (no response)
    Stop         = 0x03, // no payload (no response)
    StateChanged = 0x04, // broadcast: FocusModeState
};

struct FocusModeState {
    uint32_t active_;           // 1 = session running
    uint32_t remaining_secs_;   // 0 = unlimited (∞ mode)
    uint32_t category_;         // FocusModeCategory
    uint8_t  pad_[244];
};
static_assert(sizeof(FocusModeState) == 256);

struct FocusStartRequest {
    uint32_t duration_secs_; // 0 = unlimited
    uint32_t category_;      // FocusModeCategory
    uint8_t  pad_[248];
};
static_assert(sizeof(FocusStartRequest) <= 256);

// ── Screen Capture Service (com.freebsdx.Screencopy) ────────────────────────

// Request payload for opcode 0x01 (CaptureOutput)
struct ScreencopyCaptureRequest {
    uint32_t output_idx_;
};

// Response payload: returned in the same XBusMessage along with a shm fd via SCM_RIGHTS.
// format_ = WL_SHM_FORMAT_XRGB8888 (2).
struct ScreencopyFrameInfo {
    uint32_t width_;
    uint32_t height_;
    uint32_t stride_; // bytes per row (width * 4)
    uint32_t format_; // always 2 (WL_SHM_FORMAT_XRGB8888)
};
static_assert(sizeof(ScreencopyFrameInfo) <= 256);

// Sent from Wayland bridge → xserver when xdg_toplevel_set_title fires.
// 64 bytes — distinct from RenderMessage (36) so xserver can dispatch by size.
struct BridgeTitleMessage {
    uint32_t surface_id_;
    char     title_[60]; // null-terminated UTF-8 title
}; // 64 bytes
static_assert(sizeof(BridgeTitleMessage) == 64);

// Sent from xserver → Wayland bridge after each DRM page flip.
// Size is 28 bytes — distinct from InputMessage (20) and RenderMessage (36)
// so handleIpcMessage can dispatch on size alone.
struct PresentFeedback {
    uint32_t surface_id_;  // 0 = resolve all pending feedbacks
    uint32_t tv_sec_hi_;   // high 32 bits of seconds (0 for decades)
    uint32_t tv_sec_lo_;   // low 32 bits of seconds from the DRM flip event
    uint32_t tv_nsec_;     // nanoseconds (tv_usec * 1000)
    uint32_t refresh_ns_;  // display refresh period in ns (e.g. 16666667 for 60 Hz)
    uint32_t seq_hi_;      // flip sequence number, high word
    uint32_t seq_lo_;      // flip sequence number, low word
};
static_assert(sizeof(PresentFeedback) == 28);

// ─── Theme Service (com.freebsdx.Theme) ──────────────────────────────────────

enum class ThemeOpcode : uint32_t {
    GetTheme = 0x01, // request→response: query current dark_mode + accent_idx
    SetTheme = 0x02, // request (no response): set dark_mode + accent_idx; denied for sandboxed apps
};

struct ThemeSetRequest {
    uint32_t dark_mode_;   // 0 = light, 1 = dark
    uint32_t accent_idx_;  // 0 = Blue (#0A84FF), 1 = Purple (#BF5AF2), 2 = Orange (#FF9F0A)
    uint8_t  _pad[248];
}; // 256 bytes
static_assert(sizeof(ThemeSetRequest) == 256);

struct ThemeState {
    uint32_t dark_mode_;
    uint32_t accent_idx_;
    uint8_t  _pad[248];
}; // 256 bytes
static_assert(sizeof(ThemeState) == 256);

// ─── Wallpaper Service (com.freebsdx.Wallpaper) ──────────────────────────────

enum class WallpaperOpcode : uint32_t {
    SetWallpaper          = 0x01, // request + broadcast: set desktop wallpaper image path
    GetWallpaper          = 0x02, // request→response: query current wallpaper path
    SetWorkspaceWallpaper = 0x03, // request + broadcast: set per-workspace wallpaper
    GetWorkspaceWallpaper = 0x04, // request→response: query wallpaper for a workspace index
};

// fit_mode_ values match ImageFitMode: 0=Cover, 1=Contain, 2=Stretch, 3=Center
struct WallpaperSetRequest {
    char     path_[252];    // absolute file path to PNG / JPEG image; empty = clear
    uint32_t fit_mode_;     // 0=Cover (default), 1=Contain, 2=Stretch, 3=Center
}; // 256 bytes
static_assert(sizeof(WallpaperSetRequest) == 256);

struct WallpaperWorkspaceRequest {
    uint32_t workspace_idx_; //   4  workspace index (0-based, 0–8)
    uint32_t fit_mode_;      //   4  same fit values as WallpaperSetRequest
    char     path_[248];     // 248  absolute path; empty = no per-workspace override
};                           // = 256 bytes
static_assert(sizeof(WallpaperWorkspaceRequest) == 256);

// ─── Backlight ────────────────────────────────────────────────────────────
// com.freebsdx.Backlight — hw.acpi.video.lcd0.brightness read/write +
// keyboard brightness-key routing (KEY_BRIGHTNESSUP / KEY_BRIGHTNESSDOWN).
enum class BacklightOpcode : uint32_t {
    GetBrightness = 0x01,  // → BacklightState (any app)
    SetBrightness = 0x02,  // BacklightState request (non-sandboxed)
    StepUp        = 0x03,  // BacklightStepRequest; step up by request.step_ % (non-sandboxed)
    StepDown      = 0x04,  // BacklightStepRequest; step down by request.step_ % (non-sandboxed)
};

struct BacklightState {
    uint32_t level_;    // 0–100 %
    uint32_t none_;     // (said by the compositor) 1 = nothing here to make brighter
    uint8_t  pad_[248];
};
static_assert(sizeof(BacklightState) <= 256);

struct BacklightStepRequest {
    uint32_t step_;     // step size in percent (1–100)
    uint8_t  pad_[252];
};
static_assert(sizeof(BacklightStepRequest) <= 256);

// ─── Screenshot & Screen Recording ────────────────────────────────────────────
// com.freebsdx.Screenshot — DRM/KMS readback via captureToShm(); PNG via libpng.
//
// Print Screen: the shell shows its capture bar (CaptureBar), and says what to take (Take)
// or record (Record), each a CaptureWhat. The pictures are in ~/Pictures/Screenshots and
// on the clipboard, the videos in ~/Videos/Captures, made as they go by xrecord. Only the
// shell may ask, and nothing is captured while the screen is locked. Capture is the
// developer's command's (xserver/dev_capture.h).

enum class ScreenshotOpcode : uint32_t {
    Capture          = 0x01, // ScreenshotRequest → ScreenshotResponse + ScreenshotTaken bcast
    StopRecording    = 0x04, // (no payload)
    GetStatus        = 0x05, // → ScreenshotRecordingState
    ScreenshotTaken  = 0x06, // to the shell: ScreenshotResponse (the PNG's path)
    RecordingChanged = 0x07, // to the shell: ScreenshotRecordingState
    Take             = 0x08, // CaptureWhat → ScreenshotTaken follows
    Record           = 0x09, // CaptureWhat → RecordingChanged follows
    CaptureBar       = 0x0A, // to the shell: show the bar; payload: CaptureWhat::Part to start with
    // The Assistant's look at one window (xserver/assistant_look.h), the Assistant's alone:
    ForAssistantWhich   = 0x0B, // → AssistantWindow: which it would be (no pixels)
    ForAssistantCapture = 0x0C, // AssistantWindow (surface_id_, generation_) → AssistantWindow, the PNG beside it
};

// InputEventType additions for keyboard shortcuts (values 35–36):
//   ScreenshotCapture       = 35  (Print Screen)
//   ScreenshotCaptureRegion = 36  (Shift+Print Screen)

struct ScreenshotRequest {
    uint32_t output_idx_;    // 0 = primary output
    char     save_path_[220]; // optional override; empty = auto ~/Pictures/Screenshots/
    uint8_t  _pad[32];
};
static_assert(sizeof(ScreenshotRequest) <= 256);

struct CaptureWhat {
    enum Part : uint32_t { Screen = 0, Window = 1, Area = 2 };
    uint32_t part_;
    uint32_t output_idx_;                  // Screen, Area
    uint32_t surface_id_;                  // Window
    float    x_, y_, w_, h_;               // Area: in the output's logical pixels
    uint32_t sound_, microphone_;          // Record: the apps' sounds, the microphone
};

struct ScreenshotResponse {
    uint32_t success_;  // 1 = PNG saved OK, 0 = failed
    char     path_[252]; // absolute path of saved PNG
};
static_assert(sizeof(ScreenshotResponse) == 256);

// The window the Assistant may look at: the last one the person had before it, an app's
// own (never the desktop's, a pop-up or the Assistant's). Which says which and its
// generation; Capture takes it only if it's still that one (a new title or a new window
// makes a new generation) and the screen isn't locked, at most 1568 pixels on its longer
// side, as a PNG in a sealed, read-only memfd beside the reply. Not saved, not copied.
struct AssistantWindow {
    // Busy: one is being taken, or one was less than a second ago. TooBig: larger than any
    // screen (dragged larger, a scaled buffer): not taken.
    enum Result : uint32_t { Ok = 0, NoWindow = 1, Locked = 2, Refused = 3, Changed = 4, Failed = 5, Busy = 6, TooBig = 7 };
    uint32_t result_;
    uint32_t surface_id_;
    uint32_t generation_;
    uint32_t width_, height_;   // Capture: the picture's
    char     app_[64];          // the installed app it's from ("" if none is known)
    char     title_[172];       // the window's title, as its app set it
};
static_assert(sizeof(AssistantWindow) == 256);

struct ScreenshotRecordingState {
    enum State : uint32_t { None = 0, Recording = 1, Finishing = 2 };
    uint32_t state_;
    uint32_t seconds_;         // how long it has been
    char     why_[80];         // None: why it ended or never began, if the user didn't end it
    char     path_[168];       // None: the video, if there is one
};
static_assert(sizeof(ScreenshotRecordingState) <= 256);

// ─── Screen Cast (com.freebsdx.Cast) ─────────────────────────────────────────
// Miracast / AirPlay-compatible wireless display mirroring to LAN receivers.
//
// Flow:
//   1. xshell calls Scan to populate the receiver list.
//   2. Connect starts the session; StateChanged is broadcast on connection.
//   3. Disconnect ends the session; StateChanged broadcast follows.

enum class CastOpcode : uint32_t {
    Scan         = 0x01, // no payload; page 0 → CastReceiverPage (repeated pages)
    Connect      = 0x02, // payload: CastConnectRequest (no response)
    Disconnect   = 0x03, // no payload (no response)
    GetState     = 0x04, // → CastState
    StateChanged = 0x05, // broadcast: CastState
};

struct CastReceiver {
    char    name_[40];    // display name e.g. "Living Room TV"
    uint8_t signal_;      // 0–100 signal strength
    uint8_t protocol_;    // 0=Miracast 1=AirPlay 2=Google Cast
    uint8_t pad_[6];
};
static_assert(sizeof(CastReceiver) == 48);

struct CastReceiverPage {
    uint32_t     page_;
    uint32_t     total_;
    uint32_t     count_;   // 0–4
    uint32_t     has_more_;
    CastReceiver entries_[4]; // 4 × 48 = 192 bytes
};
static_assert(sizeof(CastReceiverPage) <= 256);

struct CastState {
    uint32_t casting_;          // 1 = session active
    char     receiver_name_[40]; // name of current receiver
    uint32_t elapsed_secs_;     // seconds since session started
    uint8_t  pad_[208];
};
static_assert(sizeof(CastState) == 256);

struct CastConnectRequest {
    char    receiver_name_[40]; // name of receiver to connect
    uint8_t pad_[216];
};
static_assert(sizeof(CastConnectRequest) == 256);

// ─── Night Shift ─────────────────────────────────────────────────────────────
// com.freebsdx.NightShift — warm color-temperature filter applied to all outputs.
// The compositor multiplies pixel RGB by a warm matrix whose blend factor is
// driven by intensity_ (0 = no effect / 6500 K, 100 = max warmth / ~2700 K).
enum class NightShiftOpcode : uint32_t {
    GetState     = 0x01, // → NightShiftState (any app)
    SetConfig    = 0x02, // NightShiftConfig → ack + StateChanged broadcast
    StateChanged = 0x03, // broadcast: NightShiftState
};

struct NightShiftState {
    uint32_t enabled_;    // 1 = filter active
    uint32_t intensity_;  // 0–100 (warmth level; 50 is a mild warm tint)
    uint32_t auto_mode_;  // 1 = auto-enable at sunset, disable at sunrise
    uint8_t  pad_[244];
};
static_assert(sizeof(NightShiftState) <= 256);

struct NightShiftConfig {
    uint32_t enabled_;
    uint32_t intensity_;
    uint32_t auto_mode_;
    uint8_t  pad_[244];
};
static_assert(sizeof(NightShiftConfig) <= 256);

// ─── Color Filter ─────────────────────────────────────────────────────────────
// com.freebsdx.ColorFilter — display color correction for color-blind users.
//
// Flow:
//   1. xshell calls GetState on connect.
//   2. SetEnabled / SetType / SetIntensity / SetMonochrome update compositor-side
//      color LUT applied to the whole display output.
//   3. StateChanged fires on any change.

enum class ColorFilterOpcode : uint32_t {
    GetState      = 0x01, // → ColorFilterState
    SetEnabled    = 0x02, // ColorFilterEnableRequest → ack
    SetType       = 0x03, // ColorFilterTypeRequest   → ack
    SetIntensity  = 0x04, // ColorFilterIntensityRequest → ack
    SetMonochrome = 0x05, // ColorFilterToggleRequest → ack
    StateChanged  = 0x06, // broadcast: ColorFilterState
};

enum class ColorFilterType : uint32_t {
    Normal       = 0,
    Deuteranopia = 1, // red-green (most common)
    Protanopia   = 2, // red-green (rare)
    Tritanopia   = 3, // blue-yellow
};

struct ColorFilterState {
    uint32_t enabled_;        // 1 = filter active
    uint32_t type_;           // ColorFilterType
    uint32_t intensity_;      // 0–100 (%)
    uint32_t monochrome_;     // 1 = full grayscale
    uint8_t  pad_[240];       // 4+4+4+4+240 = 256
};
static_assert(sizeof(ColorFilterState) == 256);

struct ColorFilterEnableRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(ColorFilterEnableRequest) <= 256);

struct ColorFilterTypeRequest {
    uint32_t type_; // ColorFilterType
    uint8_t  pad_[252];
};
static_assert(sizeof(ColorFilterTypeRequest) <= 256);

struct ColorFilterIntensityRequest {
    uint32_t intensity_; // 0–100
    uint8_t  pad_[252];
};
static_assert(sizeof(ColorFilterIntensityRequest) <= 256);

struct ColorFilterToggleRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(ColorFilterToggleRequest) <= 256);

// ─── Keyboard Backlight ───────────────────────────────────────────────────────
// com.freebsdx.KeyboardBacklight — per-key or uniform backlight brightness.
//
// Flow:
//   1. xshell calls GetState on connect; compositor reads sysfs acpi_video/kbd_backlight.
//   2. SetEnabled turns the backlight on (max brightness) or fully off (0).
//   3. SetBrightness sets 0–100 %; compositor maps to sysfs hw_max range.
//   4. StateChanged fires whenever the brightness changes (e.g. Fn key press).

enum class KeyboardBacklightOpcode : uint32_t {
    GetState      = 0x01, // → KeyboardBacklightState
    SetEnabled    = 0x02, // KeyboardBacklightEnableRequest → ack
    SetBrightness = 0x03, // KeyboardBacklightBrightnessRequest → ack
    StateChanged  = 0x04, // broadcast: KeyboardBacklightState
};

struct KeyboardBacklightState {
    uint32_t enabled_;    // 1 = backlight on
    uint32_t brightness_; // 0–100 (%)
    uint32_t available_;  // 1 = this keyboard has a light the system can set
    uint8_t  pad_[244];   // 4+4+4+244 = 256
};
static_assert(sizeof(KeyboardBacklightState) == 256);

struct KeyboardBacklightEnableRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(KeyboardBacklightEnableRequest) <= 256);

struct KeyboardBacklightBrightnessRequest {
    uint32_t brightness_; // 0–100
    uint8_t  pad_[252];
};
static_assert(sizeof(KeyboardBacklightBrightnessRequest) <= 256);

// ─── GPU Statistics ───────────────────────────────────────────────────────────
// com.freebsdx.GpuStats — real-time GPU metrics polled by xshell every 2 s.
//
// Flow:
//   1. xshell sends GetStats every 2 seconds and updates the AC card.
//   2. compositor reads sysctl dev.drm / hwmon and fills GpuStats.
//   3. INT32_MIN for temp_c_ means sensor unavailable.

enum class GpuOpcode : uint32_t {
    GetStats = 0x01, // → GpuStats (no request payload)
};

struct GpuStats {
    uint32_t usage_pct_;     // 0–100 GPU engine utilisation
    uint32_t vram_used_mb_;  // VRAM in use (MB)
    uint32_t vram_total_mb_; // total VRAM (MB)
    int32_t  temp_c_;        // junction temperature °C; INT32_MIN = unavailable
    uint32_t clock_mhz_;     // core clock (MHz)
    char     name_[32];      // device name, e.g. "AMD Radeon RX 580"
    uint8_t  pad_[204];      // 4+4+4+4+4+32+204 = 256
};
static_assert(sizeof(GpuStats) == 256);

// ── Screen Rotation Lock ──────────────────────────────────────────────────────
// com.freebsdx.RotationLock — display orientation lock for tablet / convertible
// mode.  When unlocked, the compositor listens for accelerometer events and
// auto-rotates.  When locked, it holds the current orientation.
//
// Flow:
//   1. xshell calls GetState on connect.
//   2. SetLocked=1 freezes the current orientation.
//   3. SetOrientation overrides the orientation (even while locked).
//   4. StateChanged broadcast fires after any change (sensor or manual).

enum class RotationLockOpcode : uint32_t {
    GetState       = 0x01, // → RotationLockState
    SetLocked      = 0x02, // RotationLockRequest → ack + broadcast
    SetOrientation = 0x03, // RotationOrientationRequest → ack + broadcast
    StateChanged   = 0x04, // broadcast: RotationLockState
};

// orientation_: 0=landscape, 1=portrait, 2=landscape-flipped, 3=portrait-flipped
struct RotationLockState {
    uint32_t locked_;      // 1 = rotation locked
    uint32_t orientation_; // current display orientation (see above)
    uint8_t  pad_[248];    // 4+4+248 = 256
};
static_assert(sizeof(RotationLockState) == 256);

struct RotationLockRequest {
    uint32_t locked_;
    uint8_t  pad_[252];
};
static_assert(sizeof(RotationLockRequest) <= 256);

struct RotationOrientationRequest {
    uint32_t orientation_;
    uint8_t  pad_[252];
};
static_assert(sizeof(RotationOrientationRequest) <= 256);

// ── Screen Timeout ────────────────────────────────────────────────────────────
// com.freebsdx.ScreenTimeout — quick selector for the display auto-lock delay.
// Complements the full autolock toggle already in QS; this lets the user pick
// a duration without opening Settings.  timeout_secs_==0 means "never".
//
// Flow:
//   1. xshell calls GetTimeout on connect.
//   2. SetTimeout sends the desired seconds; compositor updates LockService.
//   3. TimeoutChanged broadcast fires after any change (own or Settings app).

enum class ScreenTimeoutOpcode : uint32_t {
    GetTimeout     = 0x01, // → ScreenTimeoutState
    SetTimeout     = 0x02, // ScreenTimeoutRequest → ack + broadcast
    TimeoutChanged = 0x03, // broadcast: ScreenTimeoutState
};

struct ScreenTimeoutState {
    uint32_t timeout_secs_; // 0 = never, else seconds without input before the screen goes dark
                            // (the one in use now: on battery or plugged in)
    uint32_t plugged_in_secs_, on_battery_secs_;   // each of them
    uint8_t  pad_[244];     // 12+244 = 256
};
static_assert(sizeof(ScreenTimeoutState) == 256);

struct ScreenTimeoutRequest {
    uint32_t timeout_secs_;
    uint32_t which_;        // PowerSource: 0 both, 1 plugged in, 2 on battery
    uint8_t  pad_[248];
};
static_assert(sizeof(ScreenTimeoutRequest) <= 256);

// ── Auto-Brightness ───────────────────────────────────────────────────────────
// com.freebsdx.AutoBrightness — ambient light sensor-driven brightness control.
// When enabled, the compositor reads the ALS sensor and adjusts BacklightService
// automatically.  lux_ == UINT32_MAX means the sensor is absent or unreadable.
//
// Flow:
//   1. xshell calls GetState on connect to seed the toggle and lux label.
//   2. SetEnabled=1 activates sensor-driven adjustment; SetEnabled=0 hands
//      control back to the manual brightness slider.
//   3. StateChanged broadcast fires on every toggle AND on each sensor update
//      so the live lux reading in QS stays current without polling.

enum class AutoBrightnessOpcode : uint32_t {
    GetState     = 0x01, // → AutoBrightnessState
    SetEnabled   = 0x02, // AutoBrightnessRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: AutoBrightnessState (toggle or sensor tick)
};

struct AutoBrightnessState {
    uint32_t enabled_;  // 1 = auto-brightness active
    uint32_t lux_;      // ambient illuminance in lux; UINT32_MAX = sensor unavailable
    uint8_t  pad_[248]; // 4+4+248 = 256
};
static_assert(sizeof(AutoBrightnessState) == 256);

struct AutoBrightnessRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(AutoBrightnessRequest) <= 256);

// ── Display Refresh Rate ──────────────────────────────────────────────────────
// com.freebsdx.RefreshRate — quick selector for the primary display's refresh
// rate.  Supported rates are signalled via a bitmask so the UI can dim buttons
// for rates the current display does not support.
//
// supported_mask_ bitmask:  bit 0 = 60 Hz
//                           bit 1 = 120 Hz
//                           bit 2 = 144 Hz
//                           bit 3 = 240 Hz
//
// Flow:
//   1. xshell calls GetRate on connect; compositor reads the DRM mode list.
//   2. SetRate sends the desired hz_; compositor calls drmModeSetCrtc.
//   3. RateChanged broadcast fires after any change (own or Settings / hotplug).

enum class RefreshRateOpcode : uint32_t {
    GetRate      = 0x01, // → RefreshRateState
    SetRate      = 0x02, // RefreshRateRequest → ack + broadcast
    RateChanged  = 0x03, // broadcast: RefreshRateState
};

struct RefreshRateState {
    uint32_t current_hz_;    // active refresh rate in Hz (e.g. 60, 120, 144, 240)
    uint32_t supported_mask_;// bitmask of supported rates (see above)
    uint8_t  pad_[248];      // 4+4+248 = 256
};
static_assert(sizeof(RefreshRateState) == 256);

struct RefreshRateRequest {
    uint32_t hz_;       // desired refresh rate in Hz
    uint8_t  pad_[252];
};
static_assert(sizeof(RefreshRateRequest) <= 256);

// ── Presentation Mode ─────────────────────────────────────────────────────────
// com.freebsdx.Presentation — screen-friendly presentation toggle.
// When active: screen saver disabled, auto-lock suppressed, all notification
// pop-ups silenced.  Distinct from Focus Mode (app filtering) and DnD
// (allows lock).  Compositor holds a wakelock while active.
//
// Flow:
//   1. xshell calls GetState on connect.
//   2. SetActive toggles the mode; compositor sets the wakelock.
//   3. StateChanged broadcast fires on toggle.

enum class PresentationOpcode : uint32_t {
    GetState    = 0x01, // → PresentationState
    SetActive   = 0x02, // PresentationRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: PresentationState
};

struct PresentationState {
    uint32_t active_;   // 1 = presentation mode on
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(PresentationState) == 256);

struct PresentationRequest {
    uint32_t active_;
    uint8_t  pad_[252];
};
static_assert(sizeof(PresentationRequest) <= 256);

// ── Screenshot & Recordings ───────────────────────────────────────────────────
// com.freebsdx.Captures — screenshot and screen-recording file index.
// Compositor writes captures to ~/Pictures/Screenshots/ and ~/Videos/Captures/.
// TakeScreenshot triggers an immediate full-screen capture.
// DeleteCapture removes the file and broadcasts CapturesChanged.
//
// Flow:
//   1. xshell polls ListCaptures every 30 s (paged, newest first).
//   2. User clicks New Screenshot → TakeScreenshot → compositor captures,
//      broadcasts CapturesChanged → shell re-polls.
//   3. User clicks Delete → DeleteCapture → compositor removes file,
//      broadcasts CapturesChanged → shell re-polls.

enum class CaptureOpcode : uint32_t {
    ListCaptures    = 0x01, // uint32_t page → CapturePage
    TakeScreenshot  = 0x02, // (no payload) → CapturesChanged broadcast follows
    DeleteCapture   = 0x03, // CaptureDeleteRequest →
    CapturesChanged = 0x04, // broadcast (no payload — shell re-polls)
};

struct CaptureEntry {
    char     filename_[40]; // e.g. "Screenshot-2026-07-25-14-32.png"
    char     timestamp_[20]; // "2026-07-25 14:32"
    uint32_t type_;          // 0=Screenshot, 1=Recording
    uint32_t size_kb_;       // file size in KB
    uint8_t  pad_[4];        // 40+20+4+4+4 = 72 bytes
};
static_assert(sizeof(CaptureEntry) == 72);

struct CapturePage {
    uint32_t     page_;
    uint32_t     total_;
    uint32_t     count_;
    uint32_t     has_more_;
    CaptureEntry entries_[3]; // 16 + 3×72 = 232 ≤ 256
};
static_assert(sizeof(CapturePage) <= 256);

struct CaptureDeleteRequest {
    char    filename_[64];
    uint8_t pad_[192];
};
static_assert(sizeof(CaptureDeleteRequest) == 256);

// ── Color Profile ─────────────────────────────────────────────────────────────
// com.freebsdx.ColorProfile — ICC display color profile selection.
// Compositor applies the chosen profile to the DRM/KMS color pipeline (via
// a 3D LUT or CTM matrix).  Profile files live in /usr/share/color/icc/.
//
// Flow:
//   1. xshell calls GetProfile on connect → ColorProfileState.
//   2. User picks preset → SetProfile → compositor loads ICC LUT, broadcasts
//      ProfileChanged.

enum class ColorProfileOpcode : uint32_t {
    GetProfile     = 0x01, // → ColorProfileState
    SetProfile     = 0x02, // ColorProfileRequest →
    ProfileChanged = 0x03, // broadcast → ColorProfileState
};

struct ColorProfileState {
    uint32_t profile_;        // 0=sRGB, 1=DisplayP3, 2=AdobeRGB
    char     profile_name_[32]; // human-readable name, e.g. "Display P3"
    uint8_t  pad_[220];       // 4+32+220 = 256
};
static_assert(sizeof(ColorProfileState) == 256);

struct ColorProfileRequest {
    uint32_t profile_;
    uint8_t  pad_[252];
};
static_assert(sizeof(ColorProfileRequest) <= 256);

// ── Dev Overlay ───────────────────────────────────────────────────────────────
// com.freebsdx.DevOverlay — compositor debug visualisation mode.
// Off  : no overlay.
// FPS  : draws a real-time frame-time bar chart in the corner of every surface
//        (analogous to Flutter showPerformanceOverlay).
// Repaint: highlights repainted regions in amber each frame
//        (analogous to Flutter debugRepaintRainbowEnabled).
//
// Flow:
//   1. xshell calls GetState on connect → DevOverlayState.
//   2. User picks mode → SetMode → compositor applies overlay, broadcasts StateChanged.

enum class DevOverlayOpcode : uint32_t {
    GetState     = 0x01, // → DevOverlayState
    SetMode      = 0x02, // DevOverlayRequest →
    StateChanged = 0x03, // broadcast → DevOverlayState
};

struct DevOverlayState {
    uint32_t mode_; // 0=Off, 1=FPS, 2=Repaint
    uint8_t  pad_[252];
};
static_assert(sizeof(DevOverlayState) == 256);

struct DevOverlayRequest {
    uint32_t mode_;
    uint8_t  pad_[252];
};
static_assert(sizeof(DevOverlayRequest) <= 256);

// ── Frame Timing ──────────────────────────────────────────────────────────────
// com.freebsdx.FramePerf — compositor frame-timing statistics.
// Compositor accumulates stats over a 60-frame sliding window and exposes them
// via GetStats.  recent_[] holds the last 16 frame times in whole milliseconds
// (clamped to 255) for sparkline rendering — identical to Flutter's performance
// overlay chart data.
//
// Flow:
//   1. xshell polls GetStats every 2 s (alongside GPU stats).
//   2. No broadcast — pure pull model.

enum class FramePerfOpcode : uint32_t {
    GetStats = 0x01, // → FramePerfState
};

struct FramePerfState {
    uint64_t avg_frame_us_;  // mean frame time in µs
    uint64_t p99_frame_us_;  // 99th-percentile frame time in µs
    uint32_t jank_count_;    // frames >16.6 ms in last 60-frame window
    uint32_t vsync_misses_;  // vsync deadline misses (same window)
    uint32_t gpu_submit_us_; // mean GPU submit latency in µs
    uint32_t total_frames_;  // cumulative frames since compositor start
    uint8_t  recent_[16];    // last 16 frame durations in whole ms (0–255)
    uint8_t  pad_[208];      // 8+8+4+4+4+4+16+208 = 256
};
static_assert(sizeof(FramePerfState) == 256);

// ── Display Scaling ───────────────────────────────────────────────────────────
// com.freebsdx.DisplayScale — HiDPI fractional scaling via DRM viewport.
// scale_pct_: 100=1×, 150=1.5×, 200=2×, 300=3×.
// Compositor adjusts the KMS CRTC scaling matrix and reflows all surfaces.
//
// Flow:
//   1. xshell calls GetScale on connect → DisplayScaleState.
//   2. User picks preset → SetScale → compositor applies, broadcasts ScaleChanged.

enum class DisplayScaleOpcode : uint32_t {
    GetScale     = 0x01, // → DisplayScaleState
    SetScale     = 0x02, // DisplayScaleRequest →
    ScaleChanged = 0x03, // broadcast → DisplayScaleState
};

struct DisplayScaleState {
    uint32_t scale_pct_; // 100, 150, 200, or 300
    uint8_t  pad_[252];
};
static_assert(sizeof(DisplayScaleState) == 256);

struct DisplayScalePctRequest {
    uint32_t scale_pct_;
    uint8_t  pad_[252];
};
static_assert(sizeof(DisplayScalePctRequest) <= 256);

// ── GPU Monitor ────────────────────────────────────────────────────────────
// com.freebsdx.GpuMonitor — real-time GPU utilisation, VRAM, and temperature.

enum class GpuMonitorOpcode : uint32_t {
    GetStats     = 0x01, // → GpuStats
    StatsChanged = 0x02, // broadcast: GpuStats payload
};

struct GpuStatsDetail {
    char     name_[64];       // e.g. "AMD Radeon RX 6700"
    uint32_t util_pct_;       // 0–100
    uint32_t vram_used_mb_;
    uint32_t vram_total_mb_;
    uint32_t temp_c_;
    uint32_t fan_rpm_;        // 0 if passive / unknown
    uint8_t  pad_[172];       // 64+20+172 = 256
};
static_assert(sizeof(GpuStatsDetail) == 256);

// ── Screen Capture ─────────────────────────────────────────────────────────
// com.freebsdx.ScreenCapture — screenshots and screen recordings.

enum class ScreenCaptureOpcode : uint32_t {
    Capture       = 0x01, // ScreenCaptureRequest → ack
    ListCaptures  = 0x02, // uint32_t page → ScreenCapturePageFlat
    DeleteCapture = 0x03, // ScreenCaptureDeleteRequest → ack
    CaptureAdded  = 0x04, // broadcast: ScreenCapturePageFlat (valid_=1, page_=0)
};

struct ScreenCaptureRequest {
    uint32_t full_screen_;  // 1 = full screen; 0 = active window
    uint32_t with_cursor_;
    uint32_t delay_secs_;   // 0 = immediate
    uint8_t  pad_[244];
};
static_assert(sizeof(ScreenCaptureRequest) == 256);

struct ScreenCapturePageFlat {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    char     path_[168];
    uint64_t size_bytes_;
    uint32_t width_;
    uint32_t height_;
    uint32_t timestamp_;
    uint8_t  pad_[44];      // 16+168+8+4+4+4+44 = 248 ≤ 256
};
static_assert(sizeof(ScreenCapturePageFlat) <= 256);

struct ScreenCaptureDeleteRequest {
    char    path_[252];
    uint8_t pad_[4];
};
static_assert(sizeof(ScreenCaptureDeleteRequest) == 256);

// ── Display Arrange ────────────────────────────────────────────────────────
// com.freebsdx.DisplayArrange — multi-monitor layout, primary, and mirroring.

enum class DisplayArrangeOpcode : uint32_t {
    GetLayout     = 0x01, // uint32_t page → DisplayOutputPage
    SetPrimary    = 0x02, // DisplayOutputRequest{output_id_} → ack
    SetMirror     = 0x03, // DisplayMirrorRequest → ack
    LayoutChanged = 0x04, // broadcast (no payload — shell re-fetches)
};

struct DisplayOutputPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    uint32_t output_id_;
    uint32_t is_primary_;
    uint32_t mirroring_;    // 1 = mirrors primary
    uint32_t width_;
    uint32_t height_;
    uint32_t refresh_mhz_; // e.g. 60000 = 60 Hz
    char     name_[32];    // "HDMI-A-1"
    char     make_[32];
    char     model_[32];
    uint8_t  pad_[96];     // 40+32+32+32+96 = 232 ≤ 256
};
static_assert(sizeof(DisplayOutputPage) <= 256);

struct DisplayOutputRequest {
    uint32_t output_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(DisplayOutputRequest) == 256);

struct DisplayMirrorRequest {
    uint32_t enable_;      // 1 = enable mirroring
    uint32_t source_id_;
    uint32_t target_id_;
    uint8_t  pad_[244];
};
static_assert(sizeof(DisplayMirrorRequest) == 256);

// ── True Tone ────────────────────────────────────────────────────────────────
// com.freebsdx.TrueTone — adaptive white-balance that warms the display to the
// ambient light. Toggle + strength, mirrors the BatteryHealth state pattern.

enum class TrueToneOpcode : uint32_t {
    GetState     = 0x01, // → TrueToneState
    SetState     = 0x02, // TrueToneRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: TrueToneState
};

struct TrueToneState {
    uint32_t enabled_;    // 1 = adapting white balance to ambient light
    uint32_t strength_;   // 0-100, how far to shift toward the ambient temperature
    uint32_t ambient_k_;  // measured ambient color temperature (Kelvin), display-only
    uint8_t  pad_[244];   // 4+4+4+244 = 256
};
static_assert(sizeof(TrueToneState) == 256);

struct TrueToneRequest {
    uint32_t enabled_;
    uint32_t strength_;
    uint8_t  pad_[248]; // 4+4+248 = 256
};
static_assert(sizeof(TrueToneRequest) == 256);

}  // namespace fbx::shared
