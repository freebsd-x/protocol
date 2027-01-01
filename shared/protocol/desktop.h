#pragma once

// XBus services: the desktop: windows, shell, apps, files, notifications and accessibility.
// Part of shared/protocol.h (review #10), which includes every part.

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>

#include "shared/protocol/core.h"

namespace fbx::shared {

enum class PortalOpcode : uint32_t {
    OpenFile = 0x01,   // Request a File Picker overlay
    SaveFile = 0x02,   // Request a Save dialog overlay
    RequestCamera = 0x03,
    Handshake = 0x04,
    ListDir = 0x05,    // List a directory: DirListRequest → DirListing
    ZfsRollback = 0x06, // refused: it took the whole dataset back (a snapshot can be opened instead)
    ZfsSnapshot = 0x07, // Create a new ZFS snapshot of the current directory: ZfsActionRequest → ZfsActionResponse
};

// ── File System Portal ──────────────────────────────────────────────────────

struct DirEntry {
    char     name_[44];   // null-terminated filename (no path component)
    uint32_t is_dir_;     // 1 = directory, 0 = regular file
}; // 48 bytes

struct DirListing {
    uint32_t entry_count_; // entries in this page (0..4)
    uint32_t total_count_; // total entries in the directory
    uint32_t page_;        // 0-based page number of this response
    uint32_t has_more_;    // 1 if more pages exist after this one
    DirEntry entries_[4];  // 4 * 48 = 192 bytes
}; // 208 bytes
static_assert(sizeof(DirListing) <= 256);

struct DirListRequest {
    char     path_[252];  // null-terminated absolute path
    uint32_t page_;       // 0-based page to fetch (4 entries per page)
}; // 256 bytes
static_assert(sizeof(DirListRequest) <= 256);

// Request for ZfsRollback and ZfsSnapshot.
// For ZfsRollback: path_ is the full snapshot path, e.g. /home/user/.zfs/snapshot/snap-2026-06-29
// For ZfsSnapshot: path_ is the dataset directory, e.g. /home/user
struct ZfsActionRequest {
    char path_[252]; // null-terminated absolute path
    uint32_t _pad;   // reserved
}; // 256 bytes
static_assert(sizeof(ZfsActionRequest) == 256);

struct ZfsActionResponse {
    uint32_t success_;   // 1 = OK, 0 = error
    char     message_[252]; // human-readable result or error description
}; // 256 bytes
static_assert(sizeof(ZfsActionResponse) == 256);

// ─── Printing ─────────────────────────────────────────────────────────────────
// Service: com.freebsdx.Print (our own: IPP to printers that need no driver, by xprint).
//
// No app prints by itself. It asks (Ask), the desktop shows its print window (Show), and
// only once the user has pressed Print there (Answer) may that app hand over one document
// (Submit: a PDF in shared memory, as the message's descriptor). Ask's reply comes with
// the answer and says which paper and pages to make. "Save as PDF" is answered the same
// way; the app then saves the file through the file picker.

enum class PrintSpoolerOpcode : uint32_t {
    ListPrinters = 0x01, // page → one PrinterListPage per printer
    // 0x02-0x05: printed a file by its path. Gone.
    Ask          = 0x06, // app: PrintAsk → PrintChoice, once the user has answered
    Show         = 0x07, // to the shell: PrintShow
    Answer       = 0x08, // the shell: PrintAnswer
    Submit       = 0x09, // app: PrintSubmit and the PDF's descriptor → PrintResponse
    // Settings alone. The desktop looks for the printers and keeps what it found; what's
    // added is one of those, by its number, never an address an app gives.
    Find         = 0x0A, // page → FoundPrinterPage. Page 0 looks on the network, for two seconds
    Add          = 0x0B, // a FoundPrinterPage's id_ → AddedPrinter; for administrators
    Remove       = 0x0C, // PrinterName → AddedPrinter: one of this computer's taken away; for administrators
    AddAddress   = 0x0D, // PrinterAddress → AddedPrinter: one the look doesn't find; for administrators
};

enum class PrintPaper : uint32_t { Letter = 0, A4 = 1, Legal = 2, A3 = 3 };

struct PrinterInfo {          // 200 bytes
    char     name_[48];       // the printer's name in the printers file (null-terminated)
    char     description_[80];// human-readable description
    char     location_[64];   // e.g. "Office, 2nd floor"
    uint32_t is_default_;     // 1 = system default printer
    uint32_t state_;          // 0=idle, 1=processing, 2=stopped/disabled
};
static_assert(sizeof(PrinterInfo) == 200);

struct PrinterListPage {      // 216 bytes ≤ 256
    uint32_t total_;          // total number of printers available
    uint32_t page_;           // 0-based index of this message (one printer per page)
    uint32_t count_;          // 1, or 0 past the end
    uint32_t running_;        // always 1: printing is the desktop's own (was: cupsd running)
    PrinterInfo printer_;
    uint32_t problem_;        // PrinterProblem: what it says is wrong (0 nothing)
};
static_assert(sizeof(PrinterListPage) <= 256);

// What's wrong at a printer, the one that matters most (printer_ops.h: problemOf).
enum class PrinterProblem : uint32_t { None = 0, NoPaper = 1, Jam = 2, Open = 3, LowInk = 4, NoInk = 5, Away = 6, Attention = 7 };
// Its words, to be translated where they're shown.
inline const char* printerProblemWords(uint32_t p) {
    static constexpr const char* kWords[] = {"", "Out of paper", "Paper jam", "A cover is open", "Ink or toner is low",
                                             "Out of ink or toner", "Not answering", "Needs attention"};
    return p < 8 ? kWords[p] : "";
}

struct PrinterName {          // Remove
    char     name_[64];
};
static_assert(sizeof(PrinterName) <= 256);

struct PrinterAddress {       // AddAddress: "192.168.0.9", or with ":port"
    char     address_[64];
};
static_assert(sizeof(PrinterAddress) <= 256);

struct FoundPrinterPage {     // 220 bytes
    uint32_t valid_;          // 0: past the end
    uint32_t has_more_;
    uint32_t id_;             // of this look; another look has others
    uint32_t color_, two_sided_;
    char     name_[72];       // all of it is what the printer says of itself
    char     model_[72];
    char     place_[40];
    char     address_[16];
};
static_assert(sizeof(FoundPrinterPage) == 220);

struct AddedPrinter {
    int32_t  result_;         // 0, or -errno: -ESTALE look again, -ENEEDAUTH, -EHOSTUNREACH it didn't answer
    char     name_[64];       // what it's called in the print system
};
static_assert(sizeof(AddedPrinter) <= 256);

struct PrintAsk {             // app → compositor
    char     title_[128];     // what's printed: a file's name
    uint32_t pages_;          // how many it has, 0 if that depends on the paper
    uint32_t own_pages_;      // its pages are made already (a PDF's)
};
static_assert(sizeof(PrintAsk) <= 256);

struct PrintShow {            // compositor → shell
    uint32_t id_;             // for the answer
    uint32_t pages_;
    uint32_t own_pages_;
    char     title_[128];
    char     app_[48];        // who asks, by its executable
    // As they were left the last time:
    char     printer_[48];    // empty: Save as PDF; "?": nothing has been printed yet
    uint32_t paper_, color_, duplex_;
};
static_assert(sizeof(PrintShow) <= 256);

struct PrintAnswer {          // shell → compositor
    uint32_t id_;
    uint32_t print_;          // 0: cancelled
    char     printer_[48];    // empty: Save as PDF
    uint32_t copies_;         // 1-99
    uint32_t from_, to_;      // pages, from 1; 0: all
    uint32_t paper_;          // PrintPaper
    uint32_t color_;          // 0 colour, 1 grey
    uint32_t duplex_;         // 0 one side, 1 both (turned at the long edge), 2 (the short edge)
};
static_assert(sizeof(PrintAnswer) <= 256);

struct PrintChoice {          // compositor → app
    uint32_t print_;          // 0: cancelled, or error_ says why not
    uint32_t ticket_;         // for Submit; good once
    uint32_t save_;           // Save as PDF: no Submit, save it
    uint32_t paper_, from_, to_;
    char     error_[128];
};
static_assert(sizeof(PrintChoice) <= 256);

struct PrintSubmit { uint32_t ticket_; };

struct PrintResponse {        // 256 bytes exactly
    uint32_t success_;        // 1=OK, 0=error
    uint32_t job_id_;         // CUPS job ID on success; 0 on error
    char     message_[248];   // human-readable status or error
};
static_assert(sizeof(PrintResponse) == 256);

enum class NotificationOpcode : uint32_t {
    Post             = 0x01, // client → server: post a new notification
    Dismiss          = 0x02, // bidirectional: dismiss by id
    MuteApp          = 0x03, // NotifAppMuteRequest → (no payload response)
    UnmuteApp        = 0x04, // NotifAppMuteRequest → (no payload response)
    GetMutedApps     = 0x05, // (no payload)        → NotifMutedAppList
    MutedAppsChanged = 0x06, // broadcast after mute/unmute
    // The sender of one: what clicking it opens (NotificationOpens). Without it, its app.
    SetOpens         = 0x07,
    // The desktop alone:
    ListAll          = 0x08, // (no payload) → NotificationCount + memory: the list, the oldest first
                             // (personal_data.h's records: id, when, title, message, app, opens, what, seen)
    Clear            = 0x09, // NotificationClear
    Snooze           = 0x0A, // NotificationSnooze: away, and back after that long
    Seen             = 0x0B, // (no payload): all there are were looked at
    Changed          = 0x0C, // to the desktop: the list isn't what it was
    // For the desktop and Settings: who has sent any, or is muted. uint32_t index → NotificationSender
    Senders          = 0x0D,
};

// As NotificationPayload's timeout_ms_, to the desktop: into the list, with no card (it's
// quiet time).
inline constexpr uint32_t kNotificationNoCard = 0xFFFFFFFFu;

// Fits exactly in XBusMessage.payload_ (256 bytes)
struct NotificationPayload {
    uint32_t id_;           //   4 — assigned by server on Post; 0 in client's request
    uint32_t timeout_ms_;   //   4 — auto-dismiss after N ms; 0 = server default (5000)
    char title_[48];        //  48
    char message_[156];     // 156
    char app_name_[44];     //  44 — app identifier for per-app muting; empty = unclassified
};
static_assert(sizeof(NotificationPayload) == 256);

struct NotificationOpens {
    uint32_t id_;           // one it posted itself
    char     app_[92];      // from the desktop alone: which app ("com.freebsdx.mail"); an app opens itself
    char     what_[160];    // given to that app (XApplication::setOnOpen, or "--open" when it starts)
};
static_assert(sizeof(NotificationOpens) == 256);

struct NotificationCount { uint32_t count_, unseen_; uint8_t pad_[248]; };
static_assert(sizeof(NotificationCount) == 256);

struct NotificationClear {
    uint32_t id_;           // 0: all of app_, and of everyone if that's empty
    char     app_[44];
    uint8_t  pad_[208];
};
static_assert(sizeof(NotificationClear) == 256);

struct NotificationSnooze { uint32_t id_, minutes_; uint8_t pad_[248]; };
static_assert(sizeof(NotificationSnooze) == 256);

struct NotifAppMuteRequest {    // 256 bytes
    char    app_name_[56];      //  56 — app identifier to mute or unmute
    uint8_t pad_[200];          // 200
};
static_assert(sizeof(NotifAppMuteRequest) == 256);

struct NotificationSender {
    uint32_t index_;
    uint32_t total_;
    uint32_t muted_;
    char     app_name_[56];
    uint8_t  pad_[188];
};
static_assert(sizeof(NotificationSender) == 256);

struct NotifMutedAppList {      // 256 bytes
    uint32_t count_;            //   4 — number of valid entries
    char     names_[8][31];     // 248 — up to 8 muted app names
    uint8_t  pad_[4];           //   4
};
static_assert(sizeof(NotifMutedAppList) == 256);

enum class HardwareOpcode : uint32_t {
    GetBattery = 0x01,
    GetBacklight = 0x02,
    SetBacklight = 0x03,
    GetVolume = 0x04,
    SetVolume = 0x05,
    ToggleDashboard = 0x06
};

struct HardwareStatus {
    uint32_t battery_life_;
    uint32_t battery_state_;
    uint32_t backlight_level_;
    uint32_t volume_level_;
};

// ── Window Management ────────────────────────────────────────────────────────

enum class WindowOpcode : uint32_t {
    SetTitle     = 0x01, // client → server: set the window's title bar text
    Raise        = 0x02, // client → server: raise and focus a surface (payload: uint32_t surface_id)
    Maximize     = 0x03, // shell → server: maximize a surface (payload: uint32_t surface_id)
    SetWorkspace = 0x04, // shell → server: that workspace in view (WinWorkspaceRequest), with this window if one's given
    SetAlwaysOnTop = 0x05, // shell → server: toggle always-on-top (WinAlwaysOnTopRequest)
    Minimize     = 0x06, // shell → server: uint32_t surface_id (Raise brings it back)
    Close        = 0x07, // shell → server: uint32_t surface_id, as its close button
    // shell → server: WindowPictures. Small live pictures of windows, drawn over the shell
    // by the compositor: the shell says where, and never gets what's in them.
    Pictures     = 0x08,
    RaiseGroup   = 0x09, // shell → server: uint32_t surface_id; it and those snapped with it
    SetBadge     = 0x0A, // client → server: WindowBadgeRequest, how many things wait in its own window
};

struct WindowPicture { uint32_t surface_id_; float x_, y_, w_, h_; };   // logical pixels
struct WindowPictures {
    uint32_t      count_;      // none: they go
    uint32_t      more_;       // added to those before, not instead of them
    WindowPicture pictures_[12];
};
static_assert(sizeof(WindowPictures) <= 256);

struct WindowTitleRequest {
    uint32_t surface_id_;   // the client's own surface id
    char     title_[252];   // null-terminated UTF-8 title
};
static_assert(sizeof(WindowTitleRequest) <= 256);

// How many things wait for the user in a window (unread messages, say): the taskbar shows
// it on the app's icon. 0: none.
struct WindowBadgeRequest {
    uint32_t surface_id_;   // the client's own surface id
    uint32_t count_;
};

struct WinWorkspaceRequest {
    uint32_t surface_id_;
    uint32_t workspace_idx_;
};
static_assert(sizeof(WinWorkspaceRequest) <= 256);

struct WinAlwaysOnTopRequest {
    uint32_t surface_id_;
    uint32_t enabled_; // 1 = on, 0 = off
};
static_assert(sizeof(WinAlwaysOnTopRequest) <= 256);

// ── Shell Service ───────────────────────────────────────────────────────────

enum class ShellOpcode : uint32_t {
    WorkspaceChanged = 0x01, // server→client broadcast: active workspace index changed
    SwitcherUpdate   = 0x02, // compositor→shell: uint32_t surface_id, the one Alt+Tab is at
    SwitcherDismiss  = 0x03, // compositor→shell: Alt+Tab is over
    // compositor→shell: WindowRow, one message for each open window, the one used last
    // first. (Only the shell: what others have open is no app's business.) From the shell,
    // with nothing in it: send them.
    WindowRows       = 0x04,
    LaunchWithFile   = 0x05, // client→server→shell: open a file with a specific app
    RegisterHotkey   = 0x06, // shell→compositor: bind key combo to a shell InputEventType action
    // shell→compositor: uint32_t on/off — a shell popup that takes typing
    // (search, launcher, quick note…) is open: send the keyboard to the shell;
    // off returns it to the window that had it.
    KeyboardGrab     = 0x08,
    GetState         = 0x09, // shell→compositor, as it starts: the workspace and the windows there are
                             // already, told as WorkspaceChanged and WindowListUpdate
    // compositor→shell, every 2 s: uint32_t serial; the shell answers with the same, from the
    // thread that draws its panels. No answer for 10 s: it froze, and is started again.
    Alive            = 0x0A,
    SetInputRegion   = 0x07, // shell→compositor: ShellInputRegion — its open popups, so
                             // pointer input there goes to the shell, not the app below
    // app→compositor: FullscreenRequest — its window, while it's the one in use, covers
    // the screen with no frame, over the taskbar; off puts it back.
    Fullscreen        = 0x10,   // (0x09 and 0x0A are the shell's restart's: Alive)
    FullscreenChanged = 0x11, // compositor→that app: FullscreenRequest, how it is now
    // desktop→compositor: OpenHere. If that app has a window, it comes to the front and the
    // app gets the same message → uint32_t 1; 0: it isn't running.
    OpenHere          = 0x0B,
    // shell→compositor: TaskbarSpots, where each window's taskbar button is (a minimized
    // window shrinks into it). The whole list each time; count_ 0 clears it.
    TaskbarSpots      = 0x0C,
    // Snap layouts (#38; shared/snap_layouts.h). compositor→shell: SnapPanel, the layouts
    // under a window's maximize button; surface_id_ 0 puts them away.
    SnapPanel         = 0x0D,
    // shell→compositor: SnapPlace, a window into a zone of a layout; surface_id_ 0: snap
    // assist was put away.
    SnapPlace         = 0x0E,
    // compositor→shell: SnapAssist, the windows that could fill a zone a group has left;
    // group_ 0: it's over.
    SnapAssist        = 0x0F,
    // desktop→compositor: ShellInputRegion, where the desktop's popups are (its menus, its
    // cards; at most 8), drawn again over the windows and taking the pointer there.
    // count_ 0 clears them. Only from the client whose surface kDesktopSurfaceId is (#39).
    DesktopLift       = 0x12,
    // All the windows (three fingers up). compositor→shell: uint32_t 1 to show them, 0 to put
    // them away; shell→compositor: uint32_t 0 when it's put away (a window picked, Esc, a
    // click on nothing), so three fingers down shows the desktop again.
    AllWindows        = 0x13,
    // compositor→shell: a press on the bare desktop (no window there, none of the shell's
    // own): the on-screen keyboard goes, as a click away from a popup closes it. A press in
    // a window keeps it (it's there to type into one).
    DesktopPressed    = 0x14,
    // app→compositor: FullscreenRequest — its window, the one in use, holds the pointer: it
    // isn't shown and stays where it is, and the app's told how it moves (PointerMotion).
    // Over when the app says so, at Esc, and when another window or the desktop's own is used.
    PointerHold       = 0x15,
    PointerHeld       = 0x16,   // compositor→that app: FullscreenRequest, how it is now
    // second taskbar→compositor: its Start button. The shell's Start opens (or closes), as
    // with the Super key. No payload; only from a trusted client.
    OpenStart         = 0x17,
};

struct SnapPanel {
    uint32_t surface_id_;
    int16_t  anchor_x_, anchor_y_;                 // its maximize button's bottom middle
    int16_t  area_x_, area_y_, area_w_, area_h_;   // its screen, without the taskbar
    uint32_t layouts_;                             // those that fit, a bit each
    uint32_t by_keys_;                             // Super+Z: arrows and Enter choose
    uint8_t  pad_[232];
};
static_assert(sizeof(SnapPanel) == 256);

struct SnapPlace {
    uint32_t surface_id_;
    uint32_t group_;                               // 0: it starts one
    uint8_t  layout_, zone_;
    uint8_t  pad_[246];
};
static_assert(sizeof(SnapPlace) == 256);

struct SnapAssist {
    uint32_t group_;
    uint8_t  layout_, zone_, count_, pad0_;
    int16_t  x_, y_, w_, h_;                       // the zone, logical
    uint32_t ids_[60];                             // the one used last first
};
static_assert(sizeof(SnapAssist) == 256);

struct TaskbarSpot { uint32_t surface_id_; int16_t x_, y_; };   // its button's middle, logical
struct TaskbarSpots {
    uint32_t    count_;
    TaskbarSpot spots_[31];
    uint8_t     pad_[4];
};
static_assert(sizeof(TaskbarSpots) == 256);

struct OpenHere {
    char app_[96];           // its program's path, or "com.freebsdx.notes"
    char what_[160];         // "note:12"; empty: just to the front
};
static_assert(sizeof(OpenHere) == 256);

struct FullscreenRequest {
    uint32_t surface_id_;
    uint32_t on_;
};

// Payload for ShellOpcode::SetInputRegion (logical pixels). count_ = 0 clears it.
struct ShellInputRect { int16_t x_, y_, w_, h_; };
struct ShellInputRegion {
    uint32_t       count_;
    ShellInputRect rects_[31];
};
static_assert(sizeof(ShellInputRegion) <= 256);

// Payload for ShellOpcode::RegisterHotkey
struct HotkeyRequest {
    uint32_t action_id_;   // InputEventType value to trigger on this combo
    uint32_t keycode_;     // Linux evdev KEY_* code; 0 = unregister the action
    uint32_t modifiers_;   // Bitmask matching InputMessage.modifiers_ (Super=8, etc.)
    uint8_t  pad_[244];
};
static_assert(sizeof(HotkeyRequest) == 256);

// Payload for ShellOpcode::LaunchWithFile
struct ShellLaunchRequest {
    char app_id_[64];    // reverse-domain app identifier, e.g. "com.freebsdx.texteditor"
    char file_path_[188]; // absolute path to the file to open
}; // 252 bytes
static_assert(sizeof(ShellLaunchRequest) <= 256);

// com.freebsdx.Clipboard: a text or a picture (a PNG). Only the app in front may ask.
// What doesn't fit in a message is in a shared-memory file that comes with it.
enum class ClipboardOpcode : uint32_t {
    SetText = 0x01,
    GetText = 0x02,
    SetPicture = 0x05,   // a file
    GetPicture = 0x06,   // → uint32_t bytes, with the file if there are any
    Changed = 0x07,      // to the Wayland bridge: uint32_t, 1 if it's a picture
};

struct WorkspaceChangedPayload {
    uint32_t index_; // 0-based workspace index
};

struct WindowRow {
    uint32_t index_, count_;   // count_ 0: no windows
    uint32_t list_;            // which list it's of: a newer one takes over from one half sent
    uint32_t window_;          // the same as long as it's open, whichever surface it shows
    uint32_t surface_id_;      // the one it shows now
    uint32_t minimized_;
    uint16_t w_, h_;           // its content, for a picture's shape
    char     app_[64];         // "com.freebsdx.notes", or "" where it isn't known
    char     title_[152];
    uint32_t snap_group_;      // snapped with others (#38), 0: not
    uint8_t  snap_layout_, snap_zone_;
    uint8_t  desk_;            // the workspace it's on, 0 the first (on another than the one in view: minimized_)
    uint8_t  screen_;          // the screen it's on (the output it's mostly over), 0 the main one
    uint16_t badge_;           // how many things wait in it, as it said (WindowBadgeRequest); kMostBadge at most
};
static_assert(sizeof(WindowRow) <= 256);
inline constexpr uint32_t kMostBadge = 999;

// ── App Package Manager (com.freebsdx.AppManager) ───────────────────────────

enum class AppManagerOpcode : uint32_t {
    ListApps        = 0x01, // request→paginated response: enumerate installed apps
    Install         = 0x02, // request: install from local .xpkg or .xapp path
    Uninstall       = 0x03, // request: remove app by identifier
    GetAppInfo      = 0x04, // request→response: details for one app
    InstallProgress = 0x05, // server→all broadcast: async install/uninstall status
    // Settings > Apps: every app there is (the system's, the person's, and those that
    // can't be used and why), with what it keeps. uint32 page → AppEntry, one a reply.
    ListAll         = 0x06,
    // Reset: AppIdentifierRequest → AppDone. The app is closed if it's open and what it
    // keeps (its data, its cache, its settings) is deleted; it starts as new.
    Reset           = 0x07,
    // AppIdentifierRequest: its data folder shown in Files (made if it isn't there).
    OpenData        = 0x08,
    // Settings, before Install: AppInstallRequest → AppPackageInfo. What the package says it is
    // and who signed it. Install then refuses it if it's another by that time.
    Inspect         = 0x09,
};

// Describes one installed application (fits in XBusMessage.payload_ with page header).
struct AppInfo {
    char     identifier_[64]; // reverse-domain id, e.g. "com.freebsdx.texteditor"
    char     name_[48];       // display name, e.g. "Text Editor"
    char     version_[16];    // semver string, e.g. "1.0.0"
    char     icon_path_[80];  // absolute path to icon (PNG or SVG)
    uint32_t installed_;      // 1 = currently installed
}; // 212 bytes
static_assert(sizeof(AppInfo) == 212);

// Paginated list response (one app per message to stay ≤ 256 bytes).
struct AppList {
    uint32_t count_;    // 1 if this message carries an entry, 0 if empty result
    uint32_t total_;    // total installed apps
    uint32_t page_;     // 0-based index of this entry
    uint32_t has_more_; // 1 if more entries follow
    AppInfo  app_;
}; // 16 + 212 = 228 bytes
static_assert(sizeof(AppList) <= 256);

// Request payload for Install (path to a .xpkg archive or .xapp directory).
struct AppInstallRequest {
    char path_[252]; // absolute local path
}; // 252 bytes
static_assert(sizeof(AppInstallRequest) <= 256);

// Inspect's answer.
enum class AppPackageState : uint32_t {
    Fine = 0,
    Gone = 1,                 // no such file (or it isn't a file)
    NotAnApp = 2,             // it can't be read, or there's no app in it
    Ours = 3,                 // it says it's one of the desktop's own apps: it can't be installed
};
enum class AppPackageSigned : uint32_t {
    No = 0,                   // nobody signed it
    Trusted = 1,              // with a key that's trusted here (signer_)
    Unknown = 2,              // signed, but not with one that's trusted here
};
struct AppPackageInfo {
    AppPackageState  state_;
    AppPackageSigned signed_;
    uint32_t         only_signed_;    // 1 = only packages signed with a trusted key may be installed
    uint32_t         pad_;
    uint64_t         bytes_;          // the package's size
    char             name_[48];
    char             identifier_[64];
    char             version_[16];
    char             there_[16];      // the version installed now; "" if it isn't
    char             signer_[88];     // the key's name, or the key itself
}; // 256 bytes
static_assert(sizeof(AppPackageInfo) == 256);

// Request payload for Uninstall / GetAppInfo (app identifier string).
struct AppIdentifierRequest {
    char identifier_[252]; // e.g. "com.freebsdx.texteditor"
}; // 252 bytes
static_assert(sizeof(AppIdentifierRequest) <= 256);

// Uninstall's request (identifier_ first, as AppIdentifierRequest: one sent as that
// keeps the app's data). folder_: a bundle that can't be used, by its folder's name,
// when it has no identifier to go by.
struct AppUninstallRequest {
    char     identifier_[216];
    char     folder_[32];
    uint32_t delete_data_;    // 1 = its data, cache and settings go too
}; // 252 bytes
static_assert(sizeof(AppUninstallRequest) == 252);

// One of ListAll's.
enum class AppKind : uint8_t { System = 0, Mine = 1, Broken = 2 };
struct AppEntry {
    uint32_t total_;          // how many there are (0: none; then nothing else is set)
    uint32_t page_;
    uint32_t has_more_;
    uint8_t  kind_;           // AppKind
    uint8_t  running_;        // 1 = open now
    uint8_t  pad_[2];
    char     identifier_[32]; // "" for a broken bundle without one
    char     name_[48];       // its name, or (broken) its folder's
    char     version_[16];
    uint64_t data_bytes_;     // ~/.local/share/freebsdx/<id>/ (shared/app_data.h)
    uint64_t cache_bytes_;    // ~/.cache/freebsdx/<id>/
    uint64_t settings_bytes_; // its app-settings
    char     problem_[96];    // Broken: why it can't be used, said plainly
    char     folder_[24];     // the bundle's folder name (Uninstall's folder_ for a broken one)
}; // 256 bytes
static_assert(sizeof(AppEntry) == 256);

// Reset's answer (and a done Uninstall's, to ListAll's callers).
struct AppDone {
    int32_t result_;          // 0, or -errno (-ENOENT: no such app)
    uint8_t pad_[252];
};
static_assert(sizeof(AppDone) == 256);

// Broadcast payload for InstallProgress (sent repeatedly during install/uninstall).
struct AppInstallProgress {
    char     identifier_[64]; // which app this concerns
    uint32_t percent_;        // 0-100
    uint32_t status_;         // 0 = in_progress, 1 = success, 2 = error
    char     message_[180];   // human-readable status line
}; // 252 bytes
static_assert(sizeof(AppInstallProgress) <= 256);

// Remote package catalog opcodes (extend AppManagerOpcode)
enum class AppManagerCatalogOpcode : uint32_t {
    UpdateCatalog  = 0x10, // (no payload) → AppManagerCatalogState; downloads catalog in bg
    CatalogUpdated = 0x11, // broadcast: catalog refresh done; AppManagerCatalogState payload
    ListRemote     = 0x12, // AppManagerPageRequest → paged AppManagerRemotePage
    SearchRemote   = 0x13, // AppManagerSearchRequest → paged AppManagerRemotePage
    InstallRemote  = 0x14, // AppManagerRemoteInstallRequest → InstallProgress broadcasts
};

// Page request (reuse for ListRemote)
struct AppManagerPageRequest {   // 256 bytes
    uint32_t page_;
    uint8_t  pad_[252];
};
static_assert(sizeof(AppManagerPageRequest) == 256);

// One remote package page (header + inline entry)
struct AppManagerRemotePage {   // 256 bytes
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;             // 0 = catalog empty / page out of range
    // ── inline entry (240 bytes) ──
    char     identifier_[40];
    char     name_[40];
    char     version_[12];
    char     category_[20];
    char     description_[80];
    uint32_t size_kb_;
    uint32_t installed_;         // 1 if same identifier is locally installed
    uint8_t  entry_pad_[40];
};
static_assert(sizeof(AppManagerRemotePage) == 256);

// Search request
struct AppManagerSearchRequest {  // 256 bytes
    char     query_[128];
    uint32_t page_;
    uint8_t  pad_[124];
};
static_assert(sizeof(AppManagerSearchRequest) == 256);

// Catalog state (response to UpdateCatalog and broadcast payload for CatalogUpdated)
struct AppManagerCatalogState {   // 256 bytes
    uint32_t updating_;           // 1 = download in progress
    uint32_t total_packages_;
    uint32_t last_updated_;       // Unix timestamp of last successful fetch
    uint32_t error_;              // 1 = last update failed
    char     error_msg_[80];
    char     catalog_url_[160];
};
static_assert(sizeof(AppManagerCatalogState) == 256);

// Remote install request
struct AppManagerRemoteInstallRequest {  // 256 bytes
    char identifier_[64];
    char download_url_[192];
};
static_assert(sizeof(AppManagerRemoteInstallRequest) == 256);

// ── MIME / File Association Service (com.freebsdx.MIME) ─────────────────────

enum class MimeOpcode : uint32_t {
    QueryHandler      = 0x01, // request→response: get default handler for a file/type
    SetDefaultHandler = 0x02, // request (no response): override the default handler
    ListHandlers      = 0x03, // request→response: list all capable apps for a type
    // MimeHandlerAt → MimeHandlerList: the index_-th that can open it (count_ 0: none),
    // the default first. "Open with…" asks for each in turn (#39).
    HandlerAt         = 0x04,
};
struct MimeHandlerAt {
    char     path_[248];  // a file's name (its ending says its type)
    uint32_t is_path_;    // 1 (else path_ is a type: "text/plain")
    uint32_t index_;
};
static_assert(sizeof(MimeHandlerAt) == 256);

// Request payload for QueryHandler and ListHandlers.
// Set is_path_=1 to detect the MIME type from the file extension in path_;
// set is_path_=0 to treat path_ as a literal MIME type string (e.g. "text/plain").
struct MimeQueryRequest {
    char     path_[252]; // file path or MIME type string
    uint32_t is_path_;   // 1 = detect from path extension, 0 = literal MIME type
}; // 256 bytes
static_assert(sizeof(MimeQueryRequest) <= 256);

// Describes one app that can handle a MIME type.
struct MimeHandlerInfo {
    char     app_id_[64];    // reverse-domain identifier, e.g. "com.freebsdx.texteditor"
    char     app_name_[48];  // display name, e.g. "Text Editor"
    char     mime_type_[48]; // MIME type, e.g. "text/plain"
    uint32_t is_default_;    // 1 = this is the current system default for this MIME type
}; // 164 bytes
static_assert(sizeof(MimeHandlerInfo) <= 256);

// Paginated response for ListHandlers (one handler per message).
// QueryHandler also returns this with count_=1 and the default handler.
struct MimeHandlerList {
    uint32_t      count_;    // entries in this response (0 or 1)
    uint32_t      total_;    // total handlers available for this type
    uint32_t      page_;     // 0-based page index
    uint32_t      has_more_; // 1 if more pages exist
    MimeHandlerInfo handler_;
}; // 180 bytes
static_assert(sizeof(MimeHandlerList) <= 256);

// Request payload for SetDefaultHandler.
struct MimeSetDefaultRequest {
    char mime_type_[128]; // MIME type to reassign, e.g. "text/plain"
    char app_id_[128];    // new default app identifier
}; // 256 bytes
static_assert(sizeof(MimeSetDefaultRequest) <= 256);

// ─── Drag and Drop ────────────────────────────────────────────────────────────
// Service: com.freebsdx.DnD
//
// Flow:
//   1. Source app detects drag gesture → sends StartDrag with MIME type + payload
//   2. Compositor tracks cursor, hit-tests surfaces
//   3. Compositor sends DragEnter / DragLeave to target as cursor moves
//   4. On button release: compositor sends Drop to target, DragEnd to source
//
// MIME types: "text/uri-list" (file paths, \n separated), "text/plain"

enum class DnDOpcode : uint32_t {
    StartDrag = 0x01,  // app → server:   I'm starting a drag
    DragEnter = 0x02,  // server → target: cursor entered your surface
    DragLeave = 0x03,  // server → target: cursor left your surface
    Drop      = 0x04,  // server → target: user released — here is the data
    DragEnd   = 0x05,  // server → source: drag finished (dropped or cancelled)
    Part      = 0x06,  // either way: a part of data too long for data_ (DnDPart), all of them
                       // just before the StartDrag or the Drop, whose own data_ is empty then
};

inline constexpr uint32_t kMostDragged = 4096;   // bytes

struct DnDPart {
    uint32_t at_;           // where these belong; 0 begins anew
    uint32_t total_;        // of all the parts, at most kMostDragged
    char     bytes_[248];
};
static_assert(sizeof(DnDPart) == 256);

// The parts as they come (`have`: empty at first): what doesn't follow on is dropped.
inline void joinPart(std::string& have, const DnDPart& p) {
    if (p.at_ == 0) have.clear();
    if (p.at_ != have.size() || p.total_ > kMostDragged || p.at_ >= p.total_) { have.clear(); return; }
    have.append(p.bytes_, std::min<size_t>(sizeof(p.bytes_), p.total_ - p.at_));
}

// `data` in parts, each given to `send`.
template <class Send>
void eachPart(std::string_view data, Send&& send) {
    for (size_t at = 0; at < data.size(); at += sizeof(DnDPart::bytes_)) {
        DnDPart p{};
        p.at_ = static_cast<uint32_t>(at);
        p.total_ = static_cast<uint32_t>(data.size());
        std::memcpy(p.bytes_, data.data() + at, std::min(sizeof(p.bytes_), data.size() - at));
        send(p);
    }
}

struct DnDStartRequest {
    uint32_t surface_id_;   //  4 — source surface identifier
    char     _pad[4];       //  4 — alignment
    char     mime_type_[64];//  64
    char     data_[184];    //  184 — payload (file path, text, …)
};                          // = 256 bytes
static_assert(sizeof(DnDStartRequest) == 256);

struct DnDEvent {           // used for DragEnter, DragLeave, Drop
    float x_;               //  4 — position within target surface (logical px)
    float y_;               //  4
    char  mime_type_[64];   //  64
    char  data_[184];       //  184 — populated only for Drop
};                          // = 256 bytes
static_assert(sizeof(DnDEvent) == 256);

// ─── Accessibility ────────────────────────────────────────────────────────────
// Service: com.freebsdx.Accessibility
//
// Flow:
//   Apps call XApplication::announce(text) to push spoken text to screen readers
//   via Announce opcode → compositor broadcasts to all subscribers.
//   Apps optionally send UpdateTree pages to give screen readers a navigable tree.
//   Screen reader apps use Subscribe to register, then receive broadcast XBusMessages
//   with service_name_="com.freebsdx.Accessibility" and opcode=Announce/Tree.
//

enum class AccessibilityOpcode : uint32_t {
    Subscribe   = 0x01,  // screen reader → server: register for broadcasts; no payload
    Unsubscribe = 0x02,  // screen reader → server: deregister
    Announce    = 0x03,  // app → server: UTF-8 text to speak; broadcast to subscribers
    UpdateTree  = 0x04,  // app → server: one page of the semantic tree (paged)
    QueryTree   = 0x05,  // screen reader → server: request stored tree for focused surface
    // app → server: the user's preferences apps follow (AccessibilityPreferences
    // back). Also broadcast, with the same payload, whenever one changes.
    Preferences = 0x06,
};

// What every app follows from the accessibility settings: xkit applies them.
struct AccessibilityPreferences {
    uint32_t text_size_;       // 0 small, 1 normal, 2 large, 3 larger (text ×0.875/1/1.25/1.5)
    uint32_t reduce_motion_;   // 1: no animated movement (scrolling jumps, springs land)
};

// Announcement message: spoken text pushed by app or compositor on focus/state change.
// Fits in XBusMessage.payload_ (256 bytes).
struct AccessibilityAnnounce {
    uint32_t surface_id_;  // source surface (0 = compositor-generated)
    char     text_[252];   // UTF-8, NUL-terminated spoken text
};
static_assert(sizeof(AccessibilityAnnounce) == 256);

// One node in the serialised semantic tree.  64 bytes each.
// Trees are sent as AccessibilityTreePage messages (up to 3 nodes per message).
struct AccessibilityTreeNode {
    uint32_t id_;          // stable per-element id (lower 32 bits of pointer)
    uint32_t parent_id_;   // 0 for the root node
    char     role_[16];    // NUL-terminated: "Button","Label","TextInput","Checkbox",
                           //   "Switch","Slider","Radio","Image","ListItem","Container"
    char     label_[24];   // NUL-terminated, truncated display label
    float    x_, y_;       // absolute position (logical pixels)
    float    w_, h_;       // size (logical pixels)
    // total: 4+4+16+24+4+4+4+4 = 64 bytes
};
static_assert(sizeof(AccessibilityTreeNode) == 64);

// Paged tree payload — up to 3 nodes per XBusMessage.
struct AccessibilityTreePage {
    uint32_t surface_id_;    // which surface's tree
    uint32_t total_nodes_;   // total nodes in the full tree (all pages)
    uint32_t page_index_;    // 0-based page number
    uint32_t node_count_;    // number of valid nodes in nodes_[] (1..3)
    AccessibilityTreeNode nodes_[3];  // 3 × 64 = 192 bytes
    // total: 16 + 192 = 208 bytes ≤ 256
};
static_assert(sizeof(AccessibilityTreePage) <= 256);

// ─── Accessibility Settings (com.freebsdx.AccessibilitySettings) ─────────────
// Compositor-level a11y adjustments distinct from the semantic tree service.
// Controls global font scale, cursor size, high-contrast mode, and magnifier.
//
// Flow:
//   1. xshell calls GetSettings on connect to populate all four controls.
//   2. Each Set* call takes effect immediately (no response).
//   3. SettingsChanged is broadcast when any setting changes (e.g. from another app).

enum class AccessibilitySettingsOpcode : uint32_t {
    GetSettings     = 0x01, // → AccessibilitySettings
    SetFontSize     = 0x02, // payload: AccessibilityFontRequest   (no response)
    SetCursorScale  = 0x03, // payload: AccessibilityCursorRequest (no response)
    SetHighContrast = 0x04, // payload: AccessibilityToggleRequest (no response)
    SetMagnifier    = 0x05, // payload: AccessibilityToggleRequest (no response)
    SettingsChanged = 0x06, // broadcast: AccessibilitySettings
    SetScreenReader = 0x07, // payload: AccessibilityToggleRequest (no response) — speak announcements
};

struct AccessibilityQuickSettings {
    uint32_t font_size_preset_; // 0=S(11pt) 1=M(13pt) 2=L(16pt) 3=XL(20pt)
    float    cursor_scale_;     // 1.0–3.0
    uint32_t high_contrast_;    // 1 = enabled
    uint32_t magnifier_;        // 1 = enabled
    uint32_t screen_reader_;    // 1 = announcements are spoken (carved from pad; layout-compatible)
    uint8_t  pad_[236];         // 4+4+4+4+4+236 = 256
};
static_assert(sizeof(AccessibilityQuickSettings) == 256);

struct AccessibilityFontRequest {
    uint32_t preset_; // 0–3
    uint8_t  pad_[252];
};
static_assert(sizeof(AccessibilityFontRequest) <= 256);

struct AccessibilityCursorRequest {
    float   scale_; // 1.0–3.0
    uint8_t pad_[252];
};
static_assert(sizeof(AccessibilityCursorRequest) <= 256);

struct AccessibilityToggleRequest {
    uint32_t enabled_; // 1 = on, 0 = off
    uint8_t  pad_[252];
};
static_assert(sizeof(AccessibilityToggleRequest) <= 256);

// ─── System Tray ──────────────────────────────────────────────────────────
// com.freebsdx.Tray — status icons in the xshell taskbar.
enum class TrayOpcode : uint32_t {
    Register    = 0x01, // TrayRegisterRequest → TrayEntry (with assigned id_)
    Unregister  = 0x02, // TrayIdRequest
    SetIcon     = 0x03, // TrayUpdateRequest (value_ = new icon_path or icon_text)
    SetTooltip  = 0x04, // TrayUpdateRequest (value_ = new tooltip)
    SetStatus   = 0x05, // TrayStatusRequest
    ListEntries = 0x06, // TrayPageRequest → TrayEntryPage (one per message)
    TrayChanged = 0x07, // broadcast: tray roster changed (TrayPageRequest{page_=0} re-fetch)
    Click       = 0x08, // server→registered_app: user clicked this app's icon; TrayIdRequest
};

enum class TrayStatus : uint32_t {
    Passive   = 0,
    Active    = 1,
    Attention = 2,
    Hidden    = 3,
};

// A single tray entry: 240 bytes
struct TrayEntry {
    uint32_t id_;             // 4  — assigned by server on Register
    char     app_id_[48];     // 48 — reverse-domain app identifier
    char     icon_path_[100]; // 100 — absolute path to icon image, or ""
    char     icon_text_[8];   // 8  — UTF-8 emoji/short text fallback (e.g. "🔔")
    char     tooltip_[48];    // 48 — tooltip shown on hover
    uint32_t status_;         // 4  — TrayStatus value
    uint8_t  pad_[28];        // 28
};
static_assert(sizeof(TrayEntry) == 240);

// Paginated list response: 256 bytes
struct TrayEntryPage {
    uint32_t  page_;     // 4
    uint32_t  total_;    // 4
    uint32_t  has_more_; // 4
    uint32_t  valid_;    // 4
    TrayEntry entry_;    // 240
};
static_assert(sizeof(TrayEntryPage) == 256);

// Register request: 256 bytes (same layout as TrayEntry minus id_)
struct TrayRegisterRequest {
    char     app_id_[48];     // 48
    char     icon_path_[100]; // 100
    char     icon_text_[8];   // 8
    char     tooltip_[48];    // 48
    uint32_t status_;         // 4
    uint8_t  pad_[48];        // 48
};
static_assert(sizeof(TrayRegisterRequest) == 256);

// Unregister / Click routing: 256 bytes
struct TrayIdRequest {
    uint32_t id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(TrayIdRequest) == 256);

// SetIcon or SetTooltip: 256 bytes
struct TrayUpdateRequest {
    uint32_t id_;
    char     value_[252]; // new icon_path, icon_text, or tooltip
};
static_assert(sizeof(TrayUpdateRequest) == 256);

// SetStatus: 256 bytes
struct TrayStatusRequest {
    uint32_t id_;
    uint32_t status_; // TrayStatus value
    uint8_t  pad_[248];
};
static_assert(sizeof(TrayStatusRequest) == 256);

// Re-fetch hint broadcast (no payload needed; xshell re-fetches page 0)
struct TrayPageRequest {
    uint32_t page_;
    uint8_t  pad_[252];
};
static_assert(sizeof(TrayPageRequest) == 256);

// ─── File Chooser Portal ──────────────────────────────────────────────────
// com.freebsdx.FileChooser — lets sandboxed apps request a native file-open
// or file-save dialog that the compositor (xshell) presents on their behalf.
// Flow: app → OpenFile/SaveFile → service queues + broadcasts Show → xshell
// presents picker → xshell sends Respond → service broadcasts Response.
enum class FileChooserOpcode : uint32_t {
    OpenFile  = 0x01,  // app → service: single-file open picker
    OpenFiles = 0x02,  // app → service: multi-file open picker
    SaveFile  = 0x03,  // app → service: save-as dialog
    Show      = 0x04,  // service → xshell broadcast: present native picker
    Respond   = 0x05,  // xshell → service: user finished selection
    Response  = 0x06,  // service → the requester: result (matched by request_id_)
    // The powerbox, for sandboxed apps: the user picks in the shell, the compositor
    // opens the file, and the app gets that one descriptor and nothing else. One
    // reply to the Call, when the user has answered: count_ == 1 with the fd attached
    // and path_ set; cancelled_ == 1; or count_ == 0 with the reason in path_.
    OpenFd    = 0x07,  // app → service: read + write where allowed, else read-only
    SaveFd    = 0x08,  // app → service: writable, created if new, contents kept
    // Several at once: as OpenFd, but the reply's count_ is how many were picked, with
    // the first of them; NextFd (a FileChooserResponse with the reply's request_id_) is
    // answered with the next, by the requester alone, until each has been handed over.
    OpenFds   = 0x09,  // app → service: any number of files, up to kMaxPicked
    NextFd    = 0x0a,  // app → service: the next of them
    Aside     = 0x0b,  // service → xshell: FileChooserAside, as the windows change
};
// The picker goes with the app that asked: put away while another's window is in front, back as
// it was with that app, and closed with no answer wanted once the app is gone.
struct FileChooserAside {
    uint32_t request_id_;
    enum class Now : uint32_t { Back = 0, Away = 1, Gone = 2 } now_;
};
inline constexpr uint32_t kMaxPicked = 100;

// Filters for choosing a folder: only folders are listed, or files too, either may be
// chosen. With nothing selected, "Choose" takes the folder shown.
inline constexpr const char kPickFolder[] = "inode/directory";
inline constexpr const char kPickAny[]    = "*/*,inode/directory";

// Sent by app for OpenFile/OpenFiles/SaveFile; reused as Show broadcast payload.
// 256 bytes.
struct FileChooserRequest {
    uint32_t opcode_;            // 4  — FileChooserOpcode value
    uint32_t request_id_;        // 4  — 0 when sent by app; assigned by service for Show
    char     title_[64];         // 64 — dialog title, e.g. "Open Image"
    char     filter_mime_[48];   // 48 — MIME filter ("image/*", "video/*", "" = all)
    char     initial_path_[128]; // 128 — starting directory; empty = $HOME
    uint32_t multi_select_;      // 4  — 1 for OpenFiles
    uint32_t save_mode_;         // 4  — 1 for SaveFile (enables filename input field)
};
static_assert(sizeof(FileChooserRequest) == 256);

// Sent by xshell for Respond; broadcast by service for Response.
// Several files picked: one Respond each, in order, count_ in all of them how many.
// 256 bytes.
struct FileChooserResponse {
    uint32_t opcode_;     // 4  — FileChooserOpcode::Respond or ::Response
    uint32_t request_id_; // 4  — matches request_id_ from Show
    uint32_t cancelled_;  // 4  — 1 if user dismissed without selecting
    uint32_t count_;      // 4  — number of selected paths (1 for single, ≥1 for multi)
    char     path_[240];  // 240 — null-terminated absolute path (first path for multi)
};
static_assert(sizeof(FileChooserResponse) == 256);

// ─── Clipboard History (com.freebsdx.ClipboardHistory) ────────────────────────
// Ring-buffer of the last 30 clipboard texts. Persisted to
// ~/.freebsdx-clipboard-history. Pinned entries are never evicted.
// Triggered from xshell via Super+V → ClipboardHistoryToggle shortcut.

enum class ClipboardHistoryOpcode : uint32_t {
    GetPage        = 0x01,  // ClipHistoryPageRequest  → ClipHistoryPage
    Clear          = 0x02,  // (no payload)            → ClipHistoryStatusResponse
    Pin            = 0x03,  // ClipHistoryIdRequest    → ClipHistoryStatusResponse
    Unpin          = 0x04,  // ClipHistoryIdRequest    → ClipHistoryStatusResponse
    HistoryChanged = 0x05,  // broadcast: entry added, pinned, or cleared
    Copy           = 0x06,  // ClipHistoryIdRequest    → ClipHistoryStatusResponse: its whole text, on the clipboard
};

struct ClipHistoryEntry {         // 208 bytes
    uint32_t id_;                 // 4
    uint32_t pinned_;             // 4  — 1 = pinned (never evicted)
    uint32_t timestamp_;          // 4  — unix time
    uint32_t text_len_;           // 4  — full character count (may exceed text_[] capacity)
    char     text_[192];          // 192 — preview, null-terminated (truncated at 191)
};
static_assert(sizeof(ClipHistoryEntry) == 208);

struct ClipHistoryPage {          // 256 bytes
    uint32_t        page_;        // 4
    uint32_t        total_;       // 4
    uint32_t        has_more_;    // 4
    uint32_t        valid_;       // 4
    ClipHistoryEntry entry_;      // 208
    uint8_t         _pad[32];     // 32
};
static_assert(sizeof(ClipHistoryPage) == 256);

struct ClipHistoryPageRequest {   // 256 bytes
    uint32_t page_;
    uint8_t  _pad[252];
};
static_assert(sizeof(ClipHistoryPageRequest) == 256);

struct ClipHistoryIdRequest {     // 256 bytes
    uint32_t id_;
    uint8_t  _pad[252];
};
static_assert(sizeof(ClipHistoryIdRequest) == 256);

struct ClipHistoryStatusResponse { // 256 bytes
    uint32_t success_;
    uint32_t count_;
    uint8_t  _pad[248];
};
static_assert(sizeof(ClipHistoryStatusResponse) == 256);

// ── Reduce Motion ─────────────────────────────────────────────────────────────
// com.freebsdx.ReduceMotion — disables compositor easing and xkit transitions.
// When enabled, window open/close/move and panel slides cut instead of animate.
//
// Flow:
//   1. xshell calls GetState on connect → ReduceMotionState.
//   2. User toggles → SetEnabled → compositor sets global flag, broadcasts StateChanged.
//   3. xkit widgets read the flag before scheduling any easing step.

enum class ReduceMotionOpcode : uint32_t {
    GetState     = 0x01, // → ReduceMotionState
    SetEnabled   = 0x02, // ReduceMotionRequest →
    StateChanged = 0x03, // broadcast → ReduceMotionState
};

struct ReduceMotionState {
    uint32_t enabled_; // 1 = reduced motion active, 0 = standard animations
    uint8_t  pad_[252];
};
static_assert(sizeof(ReduceMotionState) == 256);

struct ReduceMotionRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(ReduceMotionRequest) <= 256);

// ── Accessibility ──────────────────────────────────────────────────────────
// com.freebsdx.Accessibility — system-wide a11y feature toggles.

enum class AccessibilityPanelOpcode : uint32_t {
    GetSettings     = 0x01, // → AccessibilitySettings
    SetSettings     = 0x02, // AccessibilitySettings → ack
    SettingsChanged = 0x03, // broadcast: AccessibilitySettings
};

struct AccessibilitySettings {
    uint32_t high_contrast_;
    uint32_t large_text_;
    uint32_t magnifier_;
    uint32_t magnifier_scale_; // 100–500 percent
    uint32_t screen_reader_;
    uint32_t reduce_motion_;
    uint32_t sticky_keys_;
    uint32_t slow_keys_;
    uint32_t slow_keys_delay_ms_;
    uint32_t bounce_keys_;
    uint32_t cursor_size_;     // 1–4
    uint8_t  pad_[212];        // 44+212 = 256
};
static_assert(sizeof(AccessibilitySettings) == 256);

// ── Notification Schedule ──────────────────────────────────────────────────
// com.freebsdx.NotifSchedule — quiet-hours window for Do Not Disturb.

enum class NotifScheduleOpcode : uint32_t {
    GetSchedule     = 0x01, // → NotifSchedule
    SetSchedule     = 0x02, // NotifSchedule → ack
    ScheduleChanged = 0x03, // broadcast: NotifSchedule
};

struct NotifSchedule {
    uint32_t enabled_;
    uint32_t start_hour_;
    uint32_t start_minute_;
    uint32_t end_hour_;
    uint32_t end_minute_;
    uint32_t allow_calls_;   // 1 = calls break through DND
    uint32_t allow_alarms_;
    uint32_t weekend_only_;
    uint8_t  pad_[224];      // 32+224 = 256
};
static_assert(sizeof(NotifSchedule) == 256);

// ── Do Not Disturb ──────────────────────────────────────────────────────────
// com.freebsdx.DoNotDisturb — system-wide notification silencing.

enum class DoNotDisturbOpcode : uint32_t {
    GetState     = 0x01, // → DoNotDisturbState
    SetState     = 0x02, // DoNotDisturbRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: DoNotDisturbState
};

struct DoNotDisturbState {
    uint32_t enabled_;    // 1 = notifications silenced
    uint32_t duration_;   // 0=Until off, 1=1 hour, 2=8 hours, 3=Until tomorrow
    uint32_t ends_at_ts_; // unix timestamp when DND auto-expires (0 = indefinite)
    uint8_t  pad_[244];   // 4+4+4+244 = 256
};
static_assert(sizeof(DoNotDisturbState) == 256);

struct DoNotDisturbRequest {
    uint32_t enabled_;
    uint32_t duration_;
    uint8_t  pad_[248]; // 4+4+248 = 256
};
static_assert(sizeof(DoNotDisturbRequest) == 256);

// ── App Time Limits ─────────────────────────────────────────────────────────
// com.freebsdx.AppTimeLimit — per-app daily usage limits.
//
// Flow:
//   1. Shell calls ListLimits(page) → paged AppTimeLimitPage.
//   2. User fills app name + minutes, taps Add → SetLimit(AppTimeLimitSetRequest)
//      → ack + broadcast.
//   3. User taps Remove → RemoveLimit(AppTimeLimitRemoveRequest) → ack + broadcast.
//   4. Compositor broadcasts LimitsChanged (no payload — shell re-fetches).

enum class AppTimeLimitOpcode : uint32_t {
    ListLimits    = 0x01, // uint32_t page → AppTimeLimitPage
    SetLimit      = 0x02, // AppTimeLimitSetRequest → ack + broadcast
    RemoveLimit   = 0x03, // AppTimeLimitRemoveRequest → ack + broadcast
    LimitsChanged = 0x04, // broadcast (no payload — shell re-fetches)
    LimitReached  = 0x05, // broadcast: AppTimeLimitReached (shell shows "Time's up")
    Extend        = 0x06, // AppTimeLimitAppRequest (minutes_) → ack: more time today
    CloseApp      = 0x07, // AppTimeLimitAppRequest → ack: close the app's windows
    ListUsage    = 0x08, // uint32_t page → AppTimeLimitPage: what was in use today, the longest first (limit 0: none)
};

struct AppTimeLimitPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    char     app_name_[64];
    uint32_t limit_minutes_;
    uint32_t used_minutes_today_;
    uint8_t  pad_[168];    // 16+64+8+168 = 256
};
static_assert(sizeof(AppTimeLimitPage) == 256);

struct AppTimeLimitSetRequest {
    char     app_name_[64];
    uint32_t limit_minutes_;
    uint8_t  pad_[188]; // 64+4+188 = 256
};
static_assert(sizeof(AppTimeLimitSetRequest) == 256);

struct AppTimeLimitRemoveRequest {
    char     app_name_[64];
    uint8_t  pad_[192]; // 64+192 = 256
};
static_assert(sizeof(AppTimeLimitRemoveRequest) == 256);

struct AppTimeLimitReached {
    char     app_id_[64];
    char     app_name_[64];
    uint32_t limit_minutes_;   // the daily limit, without today's extensions
    uint8_t  pad_[124];        // 64+64+4+124 = 256
};
static_assert(sizeof(AppTimeLimitReached) == 256);

struct AppTimeLimitAppRequest {
    char     app_id_[64];
    uint32_t minutes_;         // Extend: 1..240
    uint8_t  pad_[188];        // 64+4+188 = 256
};
static_assert(sizeof(AppTimeLimitAppRequest) == 256);

// ── Default Apps ─────────────────────────────────────────────────────────────
// com.freebsdx.DefaultApps — the handler app for each file-type category.
//
// Flow:
//   1. Shell calls ListDefaults(page) → paged DefaultAppPage.
//   2. User taps Cycle → CycleDefault(DefaultAppRequest) → ack + broadcast
//      (advances handler_ to the next available app for that category).
//   3. Compositor broadcasts DefaultsChanged (no payload — shell re-fetches).

enum class DefaultAppsOpcode : uint32_t {
    ListDefaults   = 0x01, // uint32_t page → DefaultAppPage
    CycleDefault   = 0x02, // DefaultAppRequest → ack + broadcast
    DefaultsChanged = 0x03, // broadcast (no payload — shell re-fetches)
    ListChoices     = 0x04, // DefaultAppChoice (category_, index_) → DefaultAppChoice
    SetDefault      = 0x05, // DefaultAppChoice (category_, app_id_) → uint32_t 1 = done; + broadcast
};

// One of the apps that could be the default for something.
struct DefaultAppChoice {
    char     category_[48];
    uint32_t index_;
    uint32_t total_;        // 0: no such category
    uint32_t chosen_;       // 1 = it's the default now
    char     app_id_[64];
    char     name_[48];
    uint8_t  pad_[84];
};
static_assert(sizeof(DefaultAppChoice) == 256);

struct DefaultAppPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    char     category_[48]; // e.g. "Web Browser", "Email", "Music"
    char     handler_[64];  // e.g. "Browser.xapp"
    uint8_t  pad_[128];     // 16+48+64+128 = 256
};
static_assert(sizeof(DefaultAppPage) == 256);

struct DefaultAppRequest {
    char     category_[48];
    uint8_t  pad_[208]; // 48+208 = 256
};
static_assert(sizeof(DefaultAppRequest) == 256);

}  // namespace fbx::shared
