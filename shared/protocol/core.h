#pragma once

// The core wire protocol: surfaces, input, the XBus message and its frozen
// layout. Part of shared/protocol.h (review #10), which includes every part.

#include <cstdint>
#include <cstddef>   // offsetof — wire-layout freeze static_asserts

namespace fbx::shared {

// What the compositor exits with when xsession restart asks: scripts/startx starts
// the desktop again on it (EX_TEMPFAIL).
inline constexpr int kSessionRestartExitCode = 75;

// How long a setting made for the user holds (LockTimeoutRequest, PowerProfileRequest).
// Kept: it's the user's choice, saved. ForNow (Battery Saver): their own stays saved, and is
// used again on Back or when the desktop next starts.
enum class HowLong : uint32_t { Kept = 0, ForNow = 1, Back = 2 };

// com.freebsdx.Session: ending the desktop session (Stop, Restart: only xsession
// may ask). AskToClose: the shell, before SignOut, a restart or switching off: the apps
// that want to be asked are, as by their close button; it goes on once none is left, nor a program running in a Terminal, nor a copy
// under way. Leave: Settings' Restart and Shut Down (DesktopLeave) are the shell's to do so.
// SignOut: the shell's Sign Out; the person's own desktop ends and
// xsessiond brings the sign-in screen back (without xsessiond's: the compositor's).
enum class DesktopSessionOpcode : uint32_t { Stop = 1, Restart = 2, SignOut = 3, SwitchUser = 4, Info = 5, AskToClose = 6, Leave = 7 };
struct DesktopCloseRequest {
    uint32_t begin_;       // 1: ask them; 0: only who's still there
};
struct DesktopCloseReply {
    uint32_t left_;        // windows still open that were asked (one that hangs isn't waited for)
    uint32_t window_;      // the first of them
    uint32_t locked_;      // 1: the screen is locked: nobody can answer
    char     title_[64];   // that window's title, or the program's name
    enum What : uint32_t { Window = 0, Program = 1, FilesJob = 2, FilesQuestion = 3 };
    uint32_t what_;        // what's waited for: a window; one that runs in a Terminal; files being copied;
                           // the answer to a copy's question (window_: where that is)
};
struct DesktopLeave {
    uint32_t off_;         // 1: switched off; 0: restarted
    uint32_t taken_;       // in the reply: 1: the shell has it. 0: there's no shell, do it yourself
};
// DesktopSessionOpcode::Info's answer, in the reply's payload.
struct DesktopSessionInfo {
    uint32_t can_switch_;   // 1: this desktop can switch user (xsessiond's, several on a seat)
    uint32_t others_;       // how many other people have a desktop open
};

enum class CommandType : uint32_t {
    DrawRect = 0,
    DrawText = 1,
    DrawPath = 2,
    SetTransform = 3,
    SetColor = 4,
    SetScissor = 5,
    DrawImage = 6,
    ResetScissor = 7  // No payload — resets scissor to the full window rect.
};

struct DrawCommand {
    CommandType type_;
    uint32_t data_offset_; // Offset into the shared data buffer
    uint32_t data_size_;
};

// Represents a rectangle (now upgraded to a Squircle with shadow) to be drawn by xrender
struct RectData {
    float x_, y_;
    float width_, height_;
    float r_, g_, b_, a_; // Color
    float border_radius_; // New: iOS-style continuous curve radius
    float shadow_blur_;   // New: Gaussian shadow spread
    float shadow_alpha_;  // New: Shadow opacity
};

struct ScissorData {
    float x_, y_;
    float width_, height_;
};

// Represents an image to be drawn
struct ImageData {
    float x_, y_;
    float width_, height_;
    uint32_t texture_id_; // Represents a server-side uploaded texture
    const uint8_t* pixel_ptr_; // New: Process-local pixel data pointer
    uint32_t pixel_width_;
    uint32_t pixel_height_;
    float uv_x0_ = 0.0f, uv_y0_ = 0.0f; // texture UV top-left  (default: full image)
    float uv_x1_ = 1.0f, uv_y1_ = 1.0f; // texture UV bottom-right
    float opacity_ = 1.0f;
};

// Represents text to be rendered via SDF
struct TextData {
    float x_, y_;
    float font_size_;
    float r_, g_, b_, a_;
    uint32_t string_length_;
    // Font selection — all zero/empty means "default UI font, Regular, Normal"
    uint16_t font_weight_;     // CSS weight: 100=Thin … 400=Regular … 700=Bold … 900=Black; 0 = default (400)
    uint8_t  font_style_;      // 0=Normal, 1=Italic, 2=Oblique
    uint8_t  _font_pad;
    char     font_family_[32]; // null-terminated family name; all-zero = default UI font
    // The actual UTF-8 character string immediately follows this struct in the buffer.
};

enum class PathOpType : uint32_t {
    MoveTo = 0,
    LineTo = 1,
    QuadTo = 2,
    CubicTo = 3,
    Close = 4
};

struct PathOp {
    PathOpType type_;
    float points_[6]; // x1, y1, x2, y2, x, y (up to 3 points)
};

// Represents a complex vector path to be drawn by the GPU
struct PathData {
    float x_, y_;
    float r_, g_, b_, a_;
    uint32_t num_ops_;
    // Followed by num_ops_ * PathOp
};

// A MouseWheel's value_b_ is how far it turned, as libinput says: kWheelNotch for one notch of
// a mouse's wheel (15 degrees; positive is down), less for a touchpad's small moves.
constexpr int32_t kWheelNotch = 15;

// IPC Input Routing Protocol
enum class InputEventType : uint32_t {
    MouseMove = 0,
    MouseButton = 1,
    KeyPress = 2,
    MouseWheel = 3,
    ThemeChanged = 4,
    WorkspaceSwitch = 5,
    SearchToggle = 6,
    DashboardToggle = 7,
    GestureSwipeBegin = 8,
    GestureSwipeUpdate = 9,
    GestureSwipeEnd = 10,
    MoveWindowToOutput = 11, // value_b_: -1 = move left, +1 = move right
    PointerLockChanged = 12, // value_a_: 1 = locked (hide cursor), 0 = unlocked (show cursor)
    CycleFocus         = 13, // Alt+Tab: value_b_: 1=forward, -1=backward
    SwitcherDismiss    = 14, // Alt key released — hide the switcher overlay
    SnapWindow         = 15, // Super+Up/Down: value_a_: 0=maximize, 2=restore

    // ── Touch (direct-touch screens) ─────────────────────────────────────────
    // value_a_ = x (absolute pixels), value_b_ = y, modifiers_ = seat_slot index
    TouchDown  = 16,
    TouchMove  = 17,
    TouchUp    = 18,  // value_a_/b_ = 0; modifiers_ = seat_slot

    // ── Stylus / tablet tool ─────────────────────────────────────────────────
    // value_a_ = x (pixels), value_b_ = y
    // modifiers_ = pressure [0..65535]  (0 = no pressure, 65535 = full)
    // char_value_ = tilt packed: high-16 = tilt_x*10, low-16 = tilt_y*10 (signed, degrees)
    StylusDown      = 19,
    StylusMove      = 20,
    StylusUp        = 21,
    StylusProximity = 22, // value_a_ = 1 (near) / 0 (left); modifiers_ = tool (0=pen,1=eraser,2=brush)

    // ── Pinch gesture (compositor-synthesised from multi-touch) ─────────────
    // GesturePinchBegin:  value_a_ = finger count
    // GesturePinchUpdate: value_a_ = dx*100, value_b_ = dy*100, modifiers_ = scale*1000
    // GesturePinchEnd:    value_a_ = 1 if cancelled, 0 if completed
    GesturePinchBegin  = 23,
    GesturePinchUpdate = 24,
    GesturePinchEnd    = 25,

    // ── IME / Composition (compositor → focused app) ─────────────────────────
    // UTF-8 payload encoding shared by ImePreedit and ImeCommit (shared/ime_text.h
    // writes and reads it; text over 8 bytes comes in parts):
    //   value_a_ = bytes 0-3 of UTF-8 string (raw byte view of int32_t)
    //   value_b_ = bytes 4-7 of UTF-8 string
    //   modifiers_ = byte length (0 = empty / clear for ImePreedit), | 0x100: more follows
    //   char_value_ = ImeCommit: how many bytes before the caret it replaces
    ImePreedit = 26, // update inline composition display; modifiers_=0 clears preedit
    ImeCommit  = 27, // insert committed UTF-8 text into the focused text field

    // ── Hardware media keys (consumed by compositor; not forwarded to apps) ──
    // value_a_ = step size in percent (positive = up, negative = down)
    BrightnessUp   = 28, // KEY_BRIGHTNESSUP (225)
    BrightnessDown = 29, // KEY_BRIGHTNESSDOWN (224)

    // ── Audio media keys (consumed by compositor; not forwarded to apps) ──────
    // AudioVolumeUp/Down: value_a_ = step size in percent (default 10)
    // AudioMute:          value_a_ = 0 (toggle)
    AudioVolumeUp   = 32, // KEY_VOLUMEUP (115)
    AudioVolumeDown = 33, // KEY_VOLUMEDOWN (114)
    AudioMute       = 34, // KEY_MUTE (113)

    // ── Screenshot shortcuts (consumed by compositor) ─────────────────────────
    // ScreenshotCapture:       Print Screen — full-screen PNG capture
    // ScreenshotCaptureRegion: Shift+Print Screen — shows region selector overlay
    ScreenshotCapture       = 35,
    ScreenshotCaptureRegion = 36,

    // ── Clipboard history overlay (consumed by xshell) ────────────────────────
    // Triggered by compositor on Super+V.
    ClipboardHistoryToggle = 37,

    // ── Color picker overlay (consumed by xshell) ─────────────────────────────
    // Triggered by compositor on Super+P.
    ColorPickerToggle = 38,

    // ── Playback media keys (broadcast to all clients via MediaPlayerService) ─
    // XF86AudioPlay(164)/Stop(166)/Next(163)/Prev(165) intercepted by input_manager.
    MediaPlay = 39, // XF86AudioPlay  — play / pause toggle
    MediaStop = 40, // XF86AudioStop  — stop playback
    MediaNext = 41, // XF86AudioNext  — next track
    MediaPrev = 42, // XF86AudioPrev  — previous track

    // ── Compositor debug overlay (consumed by compositor) ─────────────────────
    // Triggered on Super+F3. Toggles the GPU-timing HUD drawn over output 0.
    // No payload fields used.
    DebugOverlayToggle = 43,

    // ── Keyboard shortcut help overlay (consumed by xshell) ──────────────────
    // Triggered on Super+/ (slash). Toggles the shortcut reference overlay.
    ShortcutHelpToggle = 44,

    // ── Quick Note scratchpad (consumed by xshell) ────────────────────────────
    // Triggered on Super+N. Toggles the floating note scratchpad overlay.
    QuickNoteToggle = 45,

    // ── Gamepad / controller ──────────────────────────────────────────────────
    // Forwarded to the focused app and also to any app subscribed via
    // XApplication::onGamepadEvent().
    // GamepadButton: value_a_ = BTN_* evdev code, value_b_ = 1 (pressed) / 0 (released)
    //                modifiers_ = controller index (0-based)
    // GamepadAxis:   value_a_ = axis ID (0=LX,1=LY,2=RX,3=RY,4=LT,5=RT,6=DpadX,7=DpadY)
    //                value_b_ = normalised value [-1000,+1000] (triggers: [0,+1000])
    //                modifiers_ = controller index (0-based)
    GamepadButton = 30,
    GamepadAxis   = 31,

    // Compositor → Wayland bridge: the pointer is now over this surface (value_a_;
    // 0 = none of yours). Its MouseMoves are relative to that surface's origin.
    PointerSurface = 46,
    // Compositor → Wayland bridge: what's typed goes to this surface from now on (value_a_;
    // 0 = to none of yours).
    KeyboardSurface = 57,

    // Super+. : the emoji window (consumed by xshell). (48 is left for the start menu.)
    EmojiToggle = 49,
    SnapLayoutsToggle = 50,     // Super+Z: the focused window's snap layouts (#38)
    WidgetsToggle = 51,         // Super+W: the widgets board (#40; consumed by xshell)
    AssistantListen = 52,       // Super+H: the Assistant, listening (consumed by xshell)
    // The shell's menu over the whole screen (consumed by xshell): value_a_ 0 =
    // Ctrl+Alt+Del (Lock, Switch user, Sign out, Task Manager); 1 = Ctrl+Alt+Esc
    // the first time (force quit the desktop? A second press within 5 s does).
    SecureMenu = 53,

    // Compositor → the app that holds the pointer (ShellOpcode::PointerHold): it moved by
    // value_a_, value_b_ (there's no MouseMove meanwhile: it isn't anywhere).
    PointerMotion = 54,

    // (55 was Super+1..9 for the taskbar's apps, for a day.)

    // An app opened by its key (consumed by xshell): value_a_ 0 = Files, 1 = Settings.
    OpenApp = 56,

    // Input method → the focused field: what's before the caret, and where is it on
    // screen? (value_a_: the question's number.) Answered with IMEOpcode::Context.
    ImeQuery = 47,

    // ── App launcher (consumed by xshell) ─────────────────────────────────────
    // Super pressed and let go on its own. No payload fields used.
    LauncherToggle = 48,
};

struct InputMessage {
    InputEventType type_;
    int32_t value_a_;    // e.g., X coordinate or raw Linux keycode
    int32_t value_b_;    // e.g., Y coordinate or key state (1=pressed, 0=released)
    uint32_t modifiers_; // Bitmask: Shift(1), Ctrl(2), Alt(4), Super(8)
    int32_t char_value_; // For KeyPress: US-QWERTY translated Unicode codepoint; 0 = non-printable
};

// --- Compositor Multi-Surface Protocol ---

enum class RenderMessageStatus : uint32_t {
    SurfaceCreated = 0,
    FrameReady = 1,
    SurfaceClosed = 2,
    ShellSurfaceCreated = 3,
    SurfaceReady = 4,
    // Subsurface: stride_ = parent_id, damage_x_ = sub_x, damage_y_ = sub_y
    SubsurfaceCreated = 5,
    // Solid-color 1×1 buffer: stride_ = ARGB packed (0xAARRGGBB), no fd sent
    SolidColor = 6,
    // Layer-shell surface: stride_ = layer (0-3), damage_x_/y_ = anchor-resolved x/y,
    // width_/height_ = configured size. No fd on creation; FrameReady carries the buffer.
    LayerSurfaceCreated = 7,
    // xdg_dialog_v1: surface_id_ = dialog toplevel surface. No other fields used.
    DialogModalSet   = 8,
    DialogModalUnset = 9,
    // Server→client: the window is to be this size. width_/height_ = new dimensions (the
    // bridge sends an xdg configure; an xkit app draws at it: see kResizes).
    ConfigureRequest = 10,
    // Bridge→server: xdg_toplevel parent set. stride_ = parent surface_id (0 = unset).
    ToplevelParentSet = 11,
    // Bridge→server: client-initiated resize (CSD). stride_ = XDG resize edge bitmask.
    ResizeBegin = 12,
    // Bridge→server: a frame in shared memory, for clients with no GPU buffers. The
    // fd is a memory file sealed against shrinking, tightly packed RGBA8 of
    // width_ × height_. See xserver/shm_frame.h.
    ShmFrame = 13,
    // Server→client: the compositor no longer reads this buffer, so the client may draw
    // into it again. buffer_index_ = the FrameReady's (pair count << 1 | buffer). Sent
    // only to a client that put kReleases in its SurfaceCreated's buffer_index_.
    BufferReleased = 14,
    // Server→client: the user asked to close the window (its close button, Super+Q).
    // Sent in place of closing it to a client that asks to be asked (kAsksToClose).
    // The client answers at once with a CloseRequested of its own ("got it"), then
    // closes the window itself (SurfaceClosed) when it's ready, after asking about
    // unsaved work, say, or doesn't. A client that hasn't answered when asked again
    // three seconds or more later (it hangs) is closed anyway.
    // A Browser tab's (TabClosing, in stride_): it says itself, as its page changes, whether
    // it's to be asked; stride_ 1 to it is the whole window closing, and it says so back.
    CloseRequested = 15,
    // Client→server: what of a title bar the client draws itself (kDrawsBar) takes
    // clicks, as stretches of it from left to right. See kDrawsBar.
    BarSpans = 16,
    // Server→client: the window is hidden (width_ 0: another tab of its group is in
    // front of it) or shown again (width_ 1). A hidden one needn't draw.
    Visibility = 17,
    // Client→server: a tab the client draws in its own title bar (kDrawsBar): a message a
    // tab, from left to right, sent when any has changed. width_ is the tab's id (TabList's;
    // 0 with none to tell of), stride_ how many came before this one, buffer_index_ 1 on the
    // last, when they take effect. The tab is from damage_x_ to damage_y_, its close sign
    // from damage_width_ to damage_height_ (equal: none), logical pixels from the left.
    // The compositor takes the clicks that close one (the sign, the middle button on the
    // tab) and closes it itself: a page that hangs can't keep its tab open.
    BarTab = 18,
    // Client→server: one of a few areas, apart from each other, that the frame coming next
    // changes, in its pixels: damage_x_, damage_y_, damage_width_, damage_height_. That
    // FrameReady's own go around them all (and count if none of these came).
    ChangedArea = 19,
    // Client→server, of a window that said kAsksSizes: what its program asks for, a
    // WindowAsk in stride_. (The whole screen is ShellOpcode::Fullscreen.)
    WindowAsked = 20,
    // Server→client, to a window that said kAsksSizes: where on the screen its content is
    // (damage_x_, damage_y_: its top left corner), and the part of that screen its menus
    // can be in (geom_x_, geom_y_, geom_w_, geom_h_). Sent when either changes.
    WindowAt = 21,
    // Server→client: the window is the one the person is at (width_ 1: the keyboard is its,
    // or a menu's or question's of the same program, with the screen lit and unlocked) or
    // isn't any more (width_ 0). Not told: it isn't.
    InFront = 22
};

// What a Browser tab says of its closing, in a CloseRequested's stride_ (the browser and
// xwebview only). One whose page may ask to stay (it hears "beforeunload", and the person did
// something in it) is sent CloseRequested instead of being closed; one that hasn't answered
// that in two seconds hangs, and is closed.
enum class TabClosing : uint32_t {
    GotIt = 0,
    WontAsk = 1,     // closed without a word from now on (as at first)
    MayAsk = 2,      // to be sent CloseRequested first
    Asking = 3,      // the person is being asked: it's to be the tab in front
    Close = 4        // it can go: the tab, or with width_ 1 the window, if no other tab asks
};

// See RenderMessageStatus::WindowAsked.
enum class WindowAsk : uint32_t {
    Maximize = 1, Unmaximize = 2, Minimize = 3,
    Move = 4,        // it goes with the pointer, whose button is down
    OwnFrame = 5,    // the program draws the title bar, edges and shadow itself: we draw none
    OurFrame = 6,    // as at first: we draw them
    Front = 7        // it's to be in front, and in use (a link opened in it): done if the
                     // person has just clicked something, or pressed Enter; not over typing
};

// Reserved shell surface ids. The desktop shell uses kShellSurfaceId; the lock
// screen uses a DISTINCT id so it never collides with the still-running
// desktop's per-surface state (window list, double-buffer cache, client map) —
// it is drawn fullscreen above everything while locked, then torn down on
// unlock, leaving the desktop (999) untouched.
constexpr uint32_t kShellSurfaceId = 999;
constexpr uint32_t kLockSurfaceId  = 998;
// The desktop's icons (#39): Files' `--desktop`, full screen and see-through, under every
// window and over the wallpaper. A shell surface the compositor doesn't trust: it gets the
// presses on the bare desktop, and nothing more than an app may do.
constexpr uint32_t kDesktopSurfaceId = 997;
// The taskbar on the second screen: xshell's `--second-bar`, its own process. The
// compositor gives it that screen's width and the taskbar's height, puts it at that
// screen's bottom, and hides it while there's no second screen (or the same on both).
constexpr uint32_t kSecondBarSurfaceId = 996;

struct RenderMessage {
    uint32_t surface_id_;
    RenderMessageStatus status_;
    uint32_t width_;
    uint32_t height_;
    uint32_t stride_; // Added: Physical hardware alignment (pitch)

    // Damage Region (Dirty rectangle)
    float damage_x_;
    float damage_y_;
    float damage_width_;
    float damage_height_;

    // xdg_surface.set_window_geometry — content rect within the buffer.
    // geom_w_ == 0 means not set; buffer covers the full surface area.
    int32_t geom_x_{0};
    int32_t geom_y_{0};
    int32_t geom_w_{0};
    int32_t geom_h_{0};

    // Double-buffering: which of the client's alternating render buffers this
    // FrameReady refers to (0 or 1). The client draws into the buffer the
    // compositor is NOT currently sampling, so the composited scanout never
    // reads a buffer mid-rewrite (eliminates tearing). The compositor imports
    // each buffer once and composites the index named here. Default 0 keeps
    // single-buffer senders (e.g. SolidColor paths) working unchanged.
    // The bits above the first count the pairs of buffers the client has had: a window
    // of a new size draws into new ones, for the compositor to import again.
    uint32_t buffer_index_{0};
};

// "I resize": an app that draws at a new size when told one (ConfigureRequest) says so
// in SurfaceCreated's stride_, and a compositor whose windows resize that way in
// SurfaceReady's buffer_index_. Between two that both say so, the compositor decides a
// window's size; with any other, a frame's size is the window's.
constexpr uint32_t kResizes = 0x52535A31; // "RSZ1"

// "Ask me for a size": the Wayland bridge says so in SurfaceCreated's stride_. Such a
// window takes the size it draws, as one that says nothing does; but the compositor asks
// it for another (ConfigureRequest: of its content, without a shadow it draws) when it's
// maximized, snapped, on the whole screen, or dragged larger, and says in stride_ how the
// window is then: kWindowIs and the bits below.
constexpr uint32_t kAsksSizes = 0x41535A31; // "ASZ1"
constexpr uint32_t kWindowIs = 0x80000000;
constexpr uint32_t kIsMaximized = 1, kIsFullscreen = 2, kIsResizing = 4;

// "Tell me when you're done with a buffer": a client that waits for BufferReleased
// before drawing into a buffer again says so in SurfaceCreated's (or
// ShellSurfaceCreated's) buffer_index_. Without it, a client that draws faster than
// the compositor composites can rewrite the buffer being shown. A compositor that sends
// releases says so right after SurfaceReady, in a BufferReleased whose buffer_index_ is
// kReleases (which frees nothing): from then on the client waits, from its first frames.
constexpr uint32_t kReleases = 0x52454C31; // "REL1"

// "I draw at the display's scale" (HiDPI): a client says so in SurfaceCreated's (or
// ShellSurfaceCreated's) geom_x_. A compositor that tells it the scale answers with
// SurfaceReady's geom_x_ = kScales and damage_x_ = the scale (1.5 = 150%), and sends
// it a ConfigureRequest the same way (geom_x_, damage_x_; width_/height_ the window's
// size) when the scale changes. Sizes and positions stay logical; such a client draws
// its buffers at logical size × scale and says the scale it drew at in each
// FrameReady's stride_, in thousandths (0 is 1×). Its width_/height_ are the buffer's.
constexpr uint32_t kScales = 0x53434C31; // "SCL1"

// "This is how big it is": the Wayland bridge's frames (FrameReady, ShmFrame) say it in
// stride_. damage_width_ and damage_height_ are then the surface's logical size, which
// its client chose, whatever number of pixels width_ and height_ say the buffer has.
constexpr uint32_t kSized = 0x53495A31; // "SIZ1"

// "Ask me before closing my window": a client says so in SurfaceCreated's geom_y_.
// The compositor then sends it CloseRequested instead of closing it.
constexpr uint32_t kAsksToClose = 0x41534B31; // "ASK1"

// "I draw my own title bar": a client says so in SurfaceCreated's geom_w_, with the
// bar's height in geom_h_ (kBarMin to kBarMax). A compositor that lets it answers with
// SurfaceReady's geom_w_ = kDrawsBar and, in geom_h_, the width at the bar's right end
// that it draws the window's buttons in, over the client's content: the client leaves
// that empty. The bar is then the top of the client's content. With no such answer the
// compositor draws the whole bar, above the content, as for any other client.
// The bar moves the window when dragged, except where the client says its own controls
// are: BarSpans, with up to four stretches a message as {start, end} in damage_x_,
// damage_y_; damage_width_, damage_height_; geom_x_, geom_y_; geom_w_, geom_h_ (logical
// pixels from the left). stride_ is how many stretches came before this message (0: a
// new list), width_ how many are in it, height_ 1 for a light bar (dark signs on the
// buttons) and buffer_index_ 1 on the last message, when the list takes effect.
// The compositor keeps it: a client that hangs can still be moved and closed.
constexpr uint32_t kDrawsBar = 0x42415231; // "BAR1"
constexpr int32_t  kBarMin = 28, kBarMax = 64;
constexpr uint32_t kMaxBarSpans = 64;
constexpr uint32_t kMaxBarTabs = 64;

// --- System Services Bus (XBus) Protocol ---

constexpr uint32_t XBUS_MAGIC = 0x58425553; // "XBUS"

struct XBusMessage {
    uint32_t magic_{XBUS_MAGIC};
    uint32_t transaction_id_;
    char service_name_[32];
    uint32_t opcode_;
    uint8_t payload_[256];
};

// ── Wire-layout freeze (A3) ───────────────────────────────────────────────────
// These three are the core wire records that ride the SEQPACKET transport in
// every session. Their size/offset are frozen at compile time so any accidental
// reorder, field resize, or padding change is a BUILD failure in every TU that
// includes this header — not a silent field break on the wire between an app and
// a future compositor. See docs/ABI.md; extend this block when a message type
// becomes part of the stable contract. (Absolute sizes verified on amd64.)
static_assert(sizeof(XBusMessage) == 300, "XBusMessage wire size changed");
static_assert(offsetof(XBusMessage, magic_)   == 0,  "XBusMessage.magic_ must lead the record");
static_assert(offsetof(XBusMessage, opcode_)  == 40, "XBusMessage.opcode_ moved");
static_assert(offsetof(XBusMessage, payload_) == 44, "XBusMessage.payload_ moved");
static_assert(sizeof(InputMessage) == 20, "InputMessage wire size changed");
static_assert(offsetof(InputMessage, type_) == 0, "InputMessage.type_ must lead the record");
// 52 → 56: added buffer_index_ for double-buffered presentation (anti-tearing).
// Stays size-distinct from BridgeTitleMessage (64B); main.cc dispatch
// discriminates a title update from a RenderMessage by exact size.
static_assert(sizeof(RenderMessage) == 56, "RenderMessage wire size changed");
static_assert(offsetof(RenderMessage, surface_id_) == 0, "RenderMessage.surface_id_ must lead the record");


}  // namespace fbx::shared
