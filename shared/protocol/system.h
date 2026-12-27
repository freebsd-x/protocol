#pragma once

// XBus services: the system: packages, updates, disks, processes, logs, time and locale.
// Part of shared/protocol.h (review #10), which includes every part.

#include "shared/protocol/core.h"

namespace fbx::shared {

struct SystemInfo {
    uint32_t cpu_usage_; // 0-100
    uint32_t mem_used_mb_;
    uint32_t mem_total_mb_;
    uint32_t battery_percentage_;
    uint32_t is_charging_;
    uint32_t frame_count_; // New: Total frames rendered since boot
    uint32_t gpu_temp_;    // New: GPU temperature in degrees Celsius
    char uptime_[16];    // e.g. "01:23:45"
};

struct ConfigValue {
    char key_[32];
    char value_[128];
};

enum class SystemOpcode : uint32_t {
    GetStats = 0x01,
    Shutdown = 0x02 // powers the computer off (the shell and Settings only)
};

// ─── Multi-Seat ──────────────────────────────────────────────────────────────
// com.freebsdx.Seat — seat enumeration and assignment.

enum class SeatOpcode : uint32_t {
    ListSeats    = 0x01, // page in payload[0..3] → SeatPage stream
    SeatPage     = 0x02, // compositor → client: one seat per page
    GetSeatInfo  = 0x03, // SeatIdRequest → SeatPage (single seat)
    AssignOutput = 0x04, // SeatAssignRequest → ack (admin only, sandboxed denied)
    SeatChanged  = 0x05, // broadcast: seat added/removed/changed
};

struct SeatPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;        // 1 if more pages exist after this one
    uint32_t seat_id_;
    uint32_t has_keyboard_;
    uint32_t has_pointer_;
    uint32_t has_touch_;
    uint32_t output_id_;       // primary display output for this seat (0=unassigned)
    uint32_t active_surface_;  // currently focused surface on this seat (0=none)
    char     name_[32];        // e.g. "seat0", "seat1"
    char     user_[32];        // logged-in user on this seat (empty if unoccupied)
    uint8_t  pad_[152];
};
static_assert(sizeof(SeatPage) == 256);

struct SeatIdRequest {
    uint32_t seat_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(SeatIdRequest) == 256);

struct SeatAssignRequest {
    uint32_t seat_id_;
    uint32_t output_id_;
    uint8_t  pad_[248];
};
static_assert(sizeof(SeatAssignRequest) == 256);

// ── Disk Manager ─────────────────────────────────────────────────────────────
// Service name: "com.freebsdx.Disk"
// Uses geom/gpart/zpool/mount CLI tools; runs as compositor (outside Capsicum).

enum class DiskOpcode : uint32_t {
    ListDisks      = 0x01, // payload: page index → DiskListPage
    ListPartitions = 0x02, // payload: DiskPartitionsRequest → PartitionListPage
    Mount          = 0x03, // payload: DiskMountRequest → DiskStatusResponse
    Unmount        = 0x04, // payload: DiskNameRequest (device) → DiskStatusResponse
    Format         = 0x05, // payload: DiskFormatRequest → DiskStatusResponse (async)
    Eject          = 0x06, // payload: DiskNameRequest → DiskStatusResponse
    ListZpools     = 0x07, // → paged ZpoolListPage
    GetIoStats     = 0x08, // page in payload[0..3] → paged DiskIoPage (KB/s per disk)
    DiskChanged    = 0xFF, // broadcast: topology or mount state changed
};

struct DiskInfo { // 240 bytes
    char     name_[32];        //  32  e.g. "ada0"
    char     model_[64];       //  64  e.g. "Samsung SSD 860 EVO 500GB"
    char     serial_[32];      //  32  → 128
    uint64_t size_bytes_;      //   8  → 136
    uint32_t part_count_;      //   4  → 140
    uint8_t  is_removable_;    //   1  → 141
    uint8_t  _pad[99];         //  99  → 240
};
static_assert(sizeof(DiskInfo) == 240);

struct DiskListPage { // 256 bytes
    uint32_t page_, has_more_, total_, count_;
    DiskInfo disk_;
};
static_assert(sizeof(DiskListPage) == 256);

struct PartitionInfo { // 240 bytes
    char     disk_[16];        //  16  e.g. "ada0"
    char     name_[32];        //  32  e.g. "ada0p3"  → 48
    char     fs_type_[16];     //  16  e.g. "freebsd-ufs"  → 64
    char     mount_point_[64]; //  64  e.g. "/"  → 128
    char     label_[32];       //  32  → 160
    uint64_t size_bytes_;      //   8  → 168
    uint64_t used_bytes_;      //   8  → 176
    uint8_t  is_mounted_;      //   1  → 177
    uint8_t  used_known_;      //   1  → 178  used_bytes_ says something (it's mounted)
    uint8_t  _pad[62];         //  62  → 240
};
static_assert(sizeof(PartitionInfo) == 240);

struct PartitionListPage { // 256 bytes
    uint32_t      page_, has_more_, total_, count_;
    PartitionInfo partition_;
};
static_assert(sizeof(PartitionListPage) == 256);

struct ZpoolInfo { // 240 bytes
    char     name_[32];        //  32
    char     health_[16];      //  16  e.g. "ONLINE"  → 48
    char     state_[16];       //  16  → 64
    uint64_t size_bytes_;      //   8  → 72
    uint64_t used_bytes_;      //   8  → 80
    uint64_t free_bytes_;      //   8  → 88
    uint32_t dataset_count_;   //   4  → 92
    uint8_t  _pad[148];        // 148  → 240
};
static_assert(sizeof(ZpoolInfo) == 240);

struct ZpoolListPage { // 256 bytes
    uint32_t  page_, has_more_, total_, count_;
    ZpoolInfo pool_;
};
static_assert(sizeof(ZpoolListPage) == 256);

struct DiskNameRequest { // 256 bytes — used for ListPartitions, Unmount, Eject
    char name_[256];
};
static_assert(sizeof(DiskNameRequest) == 256);

struct DiskPartitionsRequest { // ListPartitions: one page of one disk's partitions
    char     disk_[32];
    uint32_t page_;
};

struct DiskMountRequest { // 256 bytes
    char device_[128];
    char mount_point_[128];
};
static_assert(sizeof(DiskMountRequest) == 256);

struct DiskFormatRequest { // 256 bytes
    char    device_[128];
    char    fs_type_[32];   // "ufs", "msdos", "xtfs"
    char    label_[64];
    uint8_t _pad[32];
};
static_assert(sizeof(DiskFormatRequest) == 256);

struct DiskStatusResponse { // 256 bytes
    uint32_t success_;
    char     message_[252];
};
static_assert(sizeof(DiskStatusResponse) == 256);

struct DiskIoEntry {
    char     name_[16];     // "ada0", "nvd0", "da0" …
    uint32_t read_kbps_;    // KB/s read  (1-second rolling sample)
    uint32_t write_kbps_;   // KB/s write
    uint32_t util_pct_;     // 0–100 utilisation
    uint8_t  pad_[4];
};
static_assert(sizeof(DiskIoEntry) == 32);

struct DiskIoPage {
    uint32_t    page_;
    uint32_t    total_;
    uint32_t    count_;        // 0–6 entries in this page
    uint32_t    has_more_;
    DiskIoEntry entries_[6];   // 6 × 32 = 192 bytes
};
static_assert(sizeof(DiskIoPage) <= 256);

// ─── SMART Disk Health (com.freebsdx.Smart) ──────────────────────────────────
// Per-drive SMART attribute summary via smartmontools / atactl(8).
//
// Flow:
//   1. xshell calls ListDrives(page=0) on connect.
//   2. No write operations; read-only panel.

enum class SmartOpcode : uint32_t {
    ListDrives = 0x01, // page in payload[0..3] → SmartPage
};

struct SmartDrive {
    char     name_[16];         // e.g. "ada0", "da1"
    char     health_[8];        // "PASSED", "FAILED", "CAUTION"
    int32_t  temp_c_;           // °C; INT32_MIN = unknown
    uint32_t reallocated_;      // reallocated sector count
    uint32_t power_on_hours_;   // total powered-on time
    uint8_t  pad_[28];
};
static_assert(sizeof(SmartDrive) == 64);

struct SmartPage {
    uint32_t   page_;
    uint32_t   total_;
    uint32_t   count_;    // 0–3
    uint32_t   has_more_;
    SmartDrive entries_[3]; // 3 × 64 = 192 bytes
};
static_assert(sizeof(SmartPage) <= 256);

// ─── Crash Reporter (com.freebsdx.CrashReporter) ────────────────────────────
// Tracks core dumps created by the system (via kern.corefile / devd(8) events).
// Each report records the faulting process, signal, and timestamp.
//
// Flow:
//   1. xshell calls ListReports on connect to populate the crash list.
//   2. DeleteReport removes a single entry; ClearAll removes all.
//   3. ReportAdded is broadcast when a new core dump arrives.

enum class CrashOpcode : uint32_t {
    ListReports  = 0x01, // page in payload[0..3] → CrashReportPage
    DeleteReport = 0x02, // payload: CrashDeleteRequest (no response)
    ClearAll     = 0x03, // no payload (no response)
    ReportAdded  = 0x04, // broadcast: CrashReport (single new entry)
};

struct CrashReport {
    char     app_[32];       // process name  e.g. "firefox"
    char     signal_[8];     // "SIGSEGV", "SIGABRT", …
    uint64_t timestamp_;     // Unix epoch seconds
    uint32_t report_id_;     // opaque handle for DeleteReport
    uint8_t  pad_[12];
};
static_assert(sizeof(CrashReport) == 64);

struct CrashReportPage {
    uint32_t    page_;
    uint32_t    total_;
    uint32_t    count_;      // 0–3 entries in this page
    uint32_t    has_more_;
    CrashReport entries_[3]; // 3 × 64 = 192 bytes
};
static_assert(sizeof(CrashReportPage) <= 256);

struct CrashDeleteRequest {
    uint32_t report_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(CrashDeleteRequest) <= 256);

// ─── Package Updates (com.freebsdx.Packages) ─────────────────────────────────
// Surfaces pending pkg(8) upgrades; maps to `pkg upgrade --dry-run` output.
//
// Flow:
//   1. xshell calls ListUpdates(page=0) on connect to populate the panel.
// Information only: they're upgraded with pkg(8).

enum class PackageOpcode : uint32_t {
    ListUpdates    = 0x01, // page in payload[0..3] → PackagePage
    // 0x02, 0x03: update all and hold, which never did anything.
    UpdateStarted  = 0x04, // broadcast: no payload
    UpdateFinished = 0x05, // broadcast: no payload (re-poll ListUpdates)
};

struct PackageUpdate {
    uint64_t total_bytes_;   // download size in bytes   (offset  0)
    uint32_t pkg_id_;        // opaque handle for Hold   (offset  8)
    uint32_t size_kb_;       // installed size delta (KB) (offset 12)
    char     name_[32];      // package name             (offset 16)
    char     old_ver_[16];   // currently installed      (offset 48)
    char     new_ver_[16];   // available version        (offset 64)
    uint8_t  pad_[16];       //                          (offset 80)
};                           // total = 96 bytes
static_assert(sizeof(PackageUpdate) == 96);

struct PackagePage {
    uint32_t      page_;
    uint32_t      total_;
    uint32_t      count_;    // 0–2 entries
    uint32_t      has_more_;
    PackageUpdate entries_[2]; // 2 × 96 = 192 bytes
};
static_assert(sizeof(PackagePage) <= 256);



// ─── System Services (com.freebsdx.Services) ─────────────────────────────────
// Exposes rc(8)-managed daemon status for key system services.
// Start/Stop map to service(8) start/stop under the hood.
//
// Flow:
//   1. xshell calls ListServices(page=0) on connect.
//   2. StartService / StopService take effect asynchronously; ServiceChanged
//      is broadcast when the daemon transitions state.

enum class ServiceOpcode : uint32_t {
    ListServices   = 0x01, // page in payload[0..3] → ServicePage
    StartService   = 0x02, // payload: ServiceRequest (no response)
    StopService    = 0x03, // payload: ServiceRequest (no response)
    ServiceChanged = 0x04, // broadcast: ServiceEntry (updated entry)
};

struct ServiceEntry {
    char     name_[32];    // e.g. "sshd", "ntpd", "cupsd"
    char     state_[8];    // "running", "stopped", "disabled"
    uint32_t pid_;         // PID when running, 0 otherwise
    uint32_t enabled_;     // 1 = rc.conf enabled (starts at boot)
    uint8_t  pad_[16];
};
static_assert(sizeof(ServiceEntry) == 64);

struct ServicePage {
    uint32_t     page_;
    uint32_t     total_;
    uint32_t     count_;   // 0–3 entries
    uint32_t     has_more_;
    ServiceEntry entries_[3]; // 3 × 64 = 192 bytes
};
static_assert(sizeof(ServicePage) <= 256);

struct ServiceRequest {
    char    name_[32];  // service name to start or stop
    uint8_t pad_[224];
};
static_assert(sizeof(ServiceRequest) <= 256);

// ─── Font Manager ──────────────────────────────────────────────────────────────

enum class FontManagerOpcode : uint32_t {
    ListFonts    = 0x01, // payload: FontPageRequest → FontListPage (paged, one font per page)
    InstallFont  = 0x02, // payload: FontInstallRequest → FontStatusResponse (async)
    RemoveFont   = 0x03, // payload: FontRemoveRequest  → FontStatusResponse (async)
    GetDesktopFont = 0x04, // → DesktopFontState: the font the desktop's Korean text is in
    SetDesktopFont = 0x05, // payload: DesktopFontState → DesktopFontState (Settings only);
                           // apps opened after it use it (shared/desktop_font.h)
    DesktopFontChanged = 0xFE, // broadcast: DesktopFontState, after SetDesktopFont
    FontsChanged = 0xFF, // broadcast: font list changed after install/remove
};

// The desktop's font (Settings > Appearance): 0 the standard, 1 X Hangul, our own, for
// Korean text, 2 X Hangul for Korean and English (sdk/xrender/hangul); and X Hangul's style:
// 0 plain, 1 Round, 2 Serif.
struct DesktopFontState { // 256 bytes
    uint32_t font_;
    uint32_t style_;
    uint8_t  _pad[248];
};
static_assert(sizeof(DesktopFontState) == 256);

struct FontInfo { // 240 bytes
    char     family_[48];            // e.g. "DejaVu Sans"
    char     style_[32];             // e.g. "Bold Italic"
    char     path_[128];             // e.g. "/usr/local/share/fonts/dejavu/DejaVuSans.ttf"
    char     format_[8];             // "TTF", "OTF", "TTC", "Type1", "BDF", "PCF"
    uint32_t is_user_installed_;     // 1 if under ~/.fonts, 0 = system font
    uint8_t  _pad[20];
};
static_assert(sizeof(FontInfo) == 240);

struct FontListPage { // 256 bytes
    uint32_t page_;
    uint32_t has_more_;
    uint32_t total_;
    uint32_t count_;    // always 1 when has entry
    FontInfo font_;
};
static_assert(sizeof(FontListPage) == 256);

struct FontPageRequest { // 256 bytes
    uint32_t page_;
    uint8_t  _pad[252];
};
static_assert(sizeof(FontPageRequest) == 256);

struct FontInstallRequest { // 256 bytes
    char path_[256];
};
static_assert(sizeof(FontInstallRequest) == 256);

struct FontRemoveRequest { // 256 bytes
    char path_[256];
};
static_assert(sizeof(FontRemoveRequest) == 256);

struct FontStatusResponse { // 256 bytes
    uint32_t success_;
    char     message_[252];
};
static_assert(sizeof(FontStatusResponse) == 256);

// ─── System Update ───────────────────────────────────────────────────────────
// com.freebsdx.Update — checks for pkg(8) updates and applies them via ZFS BEs.
//
// Flow:
//   1. xshell calls CheckForUpdates on connect and every 60 min thereafter.
//   2. UpdateService runs `pkg version -l '<'` via popen to count outdated pkgs.
//   3. UpdateService responds with UpdateAvailableState and also broadcasts
//      UpdatesAvailable so any other client can react.
//   4. When count > 0 xshell shows a badge on the taskbar updates button and
//      posts a notification. Clicking the button launches AppManager.
enum class UpdateOpcode : uint32_t {
    CheckForUpdates  = 0x01, // (no payload) → UpdateAvailableState; forks pkg check
    // 0x02: apply an update, which never did anything (see PkgOpcode::InstallDesktop).
    UpdatesAvailable = 0x03, // broadcast: UpdateAvailableState (emitted after each check)
};

struct UpdateAvailableState {
    uint32_t count_;     // packages with pending updates (0 = system is up-to-date)
    // Which: a line each ("tailscale 1.106.4_1 → 1.106.6"), as many whole lines as
    // fit, NUL-terminated. Empty from a sender that doesn't say.
    char     names_[252];
};
static_assert(sizeof(UpdateAvailableState) <= 256);

// ─── Process ──────────────────────────────────────────────────────────────────
// com.freebsdx.Process — top(1)-style process list and signal delivery.
//
// Flow:
//   1. xshell polls ListTop every 5 s alongside thermal/connections.
//   2. ProcessService reads /proc or sysctl kern.proc.all, sorts by CPU%.
//   3. Kill sends SIGTERM, or SIGKILL when that's what is asked for; the system
//      lets it reach only the user's own.
enum class ProcessOpcode : uint32_t {
    ListTop = 0x01, // → paged ProcessPage sorted by CPU% descending
    Kill    = 0x02, // ProcessKillRequest → ProcessKillResult (the shell and Task Manager)
    GetLoad = 0x03, // → SystemLoad: what the processor, disks and network have done so far
};

struct ProcessEntry {
    char     name_[32];    // its name (comm); a desktop app's as the user knows it ("Text Editor")
    uint32_t pid_;
    uint32_t cpu_pct10_;   // CPU% × 10  (e.g. 125 = 12.5 %)
    uint32_t rss_kb_;      // resident set size in KB
    char     user_[16];    // its owner's name
    uint8_t  state_;       // ki_stat (SRUN, SSLEEP, …)
    uint8_t  mine_;        // 1: the user's own, so it can be ended
    uint8_t  app_;         // 1: a desktop app
    uint8_t  pad_[1];
};
static_assert(sizeof(ProcessEntry) == 64);

struct ProcessPage {
    uint32_t     page_;
    uint32_t     total_;
    uint32_t     count_;       // entries in this page (0–3)
    uint32_t     has_more_;
    ProcessEntry entries_[3];  // 3 × 64 = 192 bytes
};
static_assert(sizeof(ProcessPage) <= 256);

struct ProcessKillRequest {
    uint32_t pid_;
    uint32_t signal_;   // 15 = SIGTERM (default), 9 = SIGKILL
    uint8_t  pad_[248];
};
static_assert(sizeof(ProcessKillRequest) <= 256);

struct ProcessKillResult {
    uint32_t ok_;
    char     message_[124];  // why not, in words for the user
};
static_assert(sizeof(ProcessKillResult) == 128);

// Totals since the computer started: two of them, and the time between, are a speed.
struct SystemLoad {
    uint64_t at_ms_;                       // when (a clock that never goes back)
    uint64_t cpu_busy_, cpu_all_;          // ticks of all the processors
    uint64_t disk_read_, disk_written_;    // bytes, of all the disks
    uint64_t net_in_, net_out_;            // bytes, of the network cards
    uint64_t mem_used_, mem_all_;          // bytes, now
};
static_assert(sizeof(SystemLoad) == 72);

// ─── USB Devices ──────────────────────────────────────────────────────────────
// com.freebsdx.Usb — usbconfig(8) / devd(8) integration for hot-plug events.
//
// Flow:
//   1. xshell calls ListDevices on connect and after each DeviceAdded/Removed.
//   2. UsbService enumerates attached devices via usbconfig -a list.
//   3. Storage devices carry mount_ (from geom/mount tables) and capacity_mb_.
//   4. Eject: unmount(8) + usbconfig power-off on the given addr_.
enum class UsbOpcode : uint32_t {
    ListDevices   = 0x01, // → paged UsbDevicePage
    Eject         = 0x02, // UsbEjectRequest → UsbEjectResult (shell only)
    DeviceAdded   = 0x03, // broadcast: UsbDevice
    DeviceRemoved = 0x04, // broadcast: UsbDevice (addr_ identifies device)
};

struct UsbDevice {
    char     name_[56];       // product string from USB descriptor
    char     mount_[56];      // mount point if storage device, else ""
    char     type_[12];       // "storage" / "hid" / "audio" / "hub" / "other"
    uint32_t capacity_mb_;    // 0 if not a mass-storage device
    uint32_t addr_;           // bus<<8 | devaddr (unique per session)
    uint8_t  pad_[108];
};
static_assert(sizeof(UsbDevice) <= 256);

struct UsbDevicePage {
    uint32_t  page_;          // 0-based
    uint32_t  total_;         // total device count
    uint32_t  count_;         // devices in this page (0 or 1)
    uint32_t  has_more_;      // 1 if another page follows
    UsbDevice device_;        // one device per page
};
static_assert(sizeof(UsbDevicePage) <= 256);

struct UsbEjectRequest {
    uint32_t addr_;           // addr_ from UsbDevice
    uint8_t  pad_[252];
};
static_assert(sizeof(UsbEjectRequest) <= 256);

// What Eject answers (com.freebsdx.Usb and com.freebsdx.UsbDevice).
struct UsbEjectResult {
    uint32_t ok_;             // 1 = it can be pulled out
    char     message_[124];   // why not, for the person
};
static_assert(sizeof(UsbEjectResult) == 128);

// ─── Cron Jobs ────────────────────────────────────────────────────────────────
// com.freebsdx.CronJobs — read/enable/run crontab(5) entries for the current
// user.  Uses crontab -l / crontab -r / at(1) for RunNow semantics.
//
// Flow:
//   1. xshell calls ListJobs on connect and on JobChanged broadcast.
//   2. SetJobEnabled rewrites the crontab with the entry commented/uncommented.
//   3. RunNow runs the command immediately via sh -c in a detached subprocess.
//   4. JobChanged is broadcast after SetJobEnabled or external crontab edit.

enum class CronOpcode : uint32_t {
    ListJobs      = 0x01, // page (uint32) in payload → CronPage
    SetJobEnabled = 0x02, // CronJobToggleRequest → ack + broadcast
    RunNow        = 0x03, // CronRunRequest → ack
    JobChanged    = 0x04, // broadcast: no payload (re-poll ListJobs)
};

struct CronEntry {           // 64 B — all fields ≤ uint32_t, no alignment hazard
    char     schedule_[24];  // cron schedule string, e.g. "*/5 * * * *"
    char     command_[32];   // command (truncated, null-terminated)
    uint32_t job_id_;        // opaque compositor-assigned id
    uint32_t enabled_;       // 1 = active, 0 = commented-out in crontab
};                           // 24+32+4+4 = 64
static_assert(sizeof(CronEntry) == 64);

struct CronPage {
    uint32_t  page_;
    uint32_t  total_;
    uint32_t  count_;       // 0–3
    uint32_t  has_more_;
    CronEntry entries_[3];  // 3 × 64 = 192 bytes
};
static_assert(sizeof(CronPage) <= 256);

struct CronJobToggleRequest {
    uint32_t job_id_;
    uint32_t enabled_;  // 1 = enable, 0 = disable
    uint8_t  pad_[248];
};
static_assert(sizeof(CronJobToggleRequest) <= 256);

struct CronRunRequest {
    uint32_t job_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(CronRunRequest) <= 256);

// ── Headless Mode ─────────────────────────────────────────────────────────────
// com.freebsdx.Headless — compositor introspection and frame capture for CI /
// automated testing when xserver is started with --headless (no DRM/KMS).
//
// Flow:
//   1. Client calls GetInfo to verify the compositor is headless and learn the
//      virtual output resolution.
//   2. Client calls CaptureFrame after any XBus round-trip to ensure the most
//      recent composite cycle has completed.  The compositor returns a
//      ScreencopyFrameInfo in the payload and the pixel data in an anonymous
//      memfd sent as an SCM_RIGHTS attachment (same wire format as Screencopy).
//
// Note: CaptureFrame is available on hardware builds too (for testing helpers)
// but GetInfo.headless_ == 0 indicates a real display is attached.

enum class HeadlessOpcode : uint32_t {
    GetInfo      = 0x01, // → HeadlessInfo
    CaptureFrame = 0x02, // → ScreencopyFrameInfo in payload + shm_fd via SCM_RIGHTS
    // Test harness: drive input without hardware and observe the result.
    InjectInput    = 0x03, // payload = InputMessage; fed into the compositor input path
    GetPointer     = 0x04, // → HeadlessPointer (current cursor position)
    GetCursorShape = 0x05, // → uint32 wp_cursor_shape value in payload[0..3]
    // A live desktop started with --remote-test: payload = its 64-character secret →
    // payload[0] = 1 if right, and this connection may then use the above.
    Unlock         = 0x06,
};

// Response to HeadlessOpcode::GetPointer — the compositor's current cursor
// position in logical pixels.
struct HeadlessPointer {
    float   x_;
    float   y_;
    uint8_t pad_[248];  // 4+4+248 = 256
};

struct HeadlessInfo {
    uint32_t headless_;     // 1 when xserver was started with --headless
    uint32_t width_;        // virtual output width  (pixels)
    uint32_t height_;       // virtual output height (pixels)
    uint32_t frame_count_;  // total frames composited since start
    uint8_t  pad_[240];     // 4+4+4+4+240 = 256
};
static_assert(sizeof(HeadlessInfo) == 256);

// ── Startup Items ─────────────────────────────────────────────────────────────
// com.freebsdx.StartupItems — manage login-time autostart entries.
// Reads ~/.config/autostart/*.desktop and the compositor's own registry.
//
// Flow:
//   1. xshell calls ListItems on connect and on ItemsChanged broadcast.
//   2. SetEnabled rewrites the Hidden= field in the .desktop entry.
//   3. RemoveItem deletes the .desktop file (builtin_ entries are immune).
//   4. ItemsChanged is broadcast after any mutation or external file change.

enum class StartupOpcode : uint32_t {
    ListItems    = 0x01, // page (uint32) in payload → StartupPage
    SetEnabled   = 0x02, // StartupToggleRequest → ack + broadcast
    RemoveItem   = 0x03, // StartupRemoveRequest → ack + broadcast
    ItemsChanged = 0x04, // broadcast: no payload (re-poll ListItems)
};

struct StartupEntry {           // 64 B — no uint64_t, no alignment hazard
    char     name_[32];         // display name (null-terminated)
    char     exec_[16];         // short executable name (null-terminated)
    uint32_t item_id_;          // opaque compositor-assigned id
    uint32_t enabled_;          // 1 = will launch at login
    uint32_t builtin_;          // 1 = system entry (remove not allowed)
    uint8_t  pad_[4];           // 32+16+4+4+4+4 = 64
};
static_assert(sizeof(StartupEntry) == 64);

struct StartupPage {
    uint32_t      page_;
    uint32_t      total_;
    uint32_t      count_;       // 0–3
    uint32_t      has_more_;
    StartupEntry  entries_[3];  // 3 × 64 = 192 bytes
};                              // 16 + 192 = 208 ≤ 256
static_assert(sizeof(StartupPage) <= 256);

struct StartupToggleRequest {
    uint32_t item_id_;
    uint32_t enabled_;
    uint8_t  pad_[248];
};
static_assert(sizeof(StartupToggleRequest) <= 256);

struct StartupRemoveRequest {
    uint32_t item_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(StartupRemoveRequest) <= 256);

// ── Mounted Volumes ───────────────────────────────────────────────────────────
// com.freebsdx.MountedVolumes — df(1)-style snapshot of all mounted file
// systems with capacity and usage data.
//
// Flow:
//   1. xshell calls ListVolumes on connect and every 5 seconds.
//   2. Compositor reads getmntinfo(3) / statfs(2) and returns pages.
//   3. No broadcast — purely polled.

enum class MountedVolOpcode : uint32_t {
    ListVolumes = 0x01, // page (uint32) in payload → VolumePage
};

struct VolumeEntry {        // 64 B — uint64_t fields first
    uint64_t total_kb_;     // total capacity in kibibytes
    uint64_t used_kb_;      // used kibibytes
    char     mount_[32];    // mount point path (null-terminated)
    char     fstype_[12];   // filesystem type, e.g. "zfs", "ufs", "tmpfs"
    uint32_t readonly_;     // 1 = mounted read-only
};                          // 8+8+32+12+4 = 64
static_assert(sizeof(VolumeEntry) == 64);

struct VolumePage {
    uint32_t    page_;
    uint32_t    total_;
    uint32_t    count_;     // 0–3
    uint32_t    has_more_;
    VolumeEntry entries_[3]; // 3 × 64 = 192
};                           // 16 + 192 = 208 ≤ 256
static_assert(sizeof(VolumePage) <= 256);

// ── Environment Variables ─────────────────────────────────────────────────────
// com.freebsdx.EnvVars — view and edit the compositor session's environment.
// System-inherited vars (PATH, HOME, USER, SHELL, …) are read-only; any var
// the user sets via SetVar is mutable and can be removed with UnsetVar.
//
// Flow:
//   1. xshell calls ListVars on connect to populate the AC list.
//   2. SetVar writes key=value into the session environ and broadcasts.
//   3. UnsetVar removes the key from environ and broadcasts.
//   4. EnvChanged broadcast fires after any set/unset — no polling.

enum class EnvVarOpcode : uint32_t {
    ListVars   = 0x01, // page (uint32) in payload → EnvVarPage
    SetVar     = 0x02, // EnvSetRequest → ack + broadcast
    UnsetVar   = 0x03, // EnvUnsetRequest → ack + broadcast
    EnvChanged = 0x04, // broadcast: no payload (re-poll ListVars)
};

struct EnvVarEntry {        // 64 B — no uint64_t
    char     key_[32];      // env var name  (null-terminated)
    char     value_[24];    // value snippet (truncated, null-terminated)
    uint32_t readonly_;     // 1 = system-inherited; UnsetVar not allowed
    uint32_t entry_id_;     // opaque id for targeted UnsetVar
};                          // 32+24+4+4 = 64
static_assert(sizeof(EnvVarEntry) == 64);

struct EnvVarPage {
    uint32_t    page_;
    uint32_t    total_;
    uint32_t    count_;      // 0–3
    uint32_t    has_more_;
    EnvVarEntry entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(EnvVarPage) <= 256);

struct EnvSetRequest {
    char key_[64];    // var name (null-terminated)
    char value_[192]; // value (null-terminated); 64+192 = 256
};
static_assert(sizeof(EnvSetRequest) == 256);

struct EnvUnsetRequest {
    char    key_[64];    // var name (null-terminated)
    uint8_t pad_[192];   // 64+192 = 256
};
static_assert(sizeof(EnvUnsetRequest) == 256);

// ── USB Devices ───────────────────────────────────────────────────────────────
// com.freebsdx.UsbDevices — live snapshot of connected USB devices.
// Compositor reads usbconfig(8) / libusb on FreeBSD, /sys/bus/usb on Linux.
// No management operations — read-only enumeration.
//
// Flow:
//   1. xshell calls ListDevices on connect and every 5 s.
//   2. Rescan requests an immediate re-enumeration before the next page fetch.
//   3. No broadcast — client polls on its own schedule.

enum class UsbDevOpcode : uint32_t {
    ListDevices = 0x01, // page (uint32) in payload → UsbDevPage
    Rescan      = 0x02, // no payload → ack (triggers fresh enumeration)
};

struct UsbDevEntry {       // 64 B — no uint64_t
    char     name_[32];    // device product name (null-terminated)
    char     class_[8];    // class string: "HID", "MSC", "CDC", "HUB", "AUD", …
    uint32_t vid_;         // USB Vendor ID  (e.g. 0x05AC = Apple)
    uint32_t pid_;         // USB Product ID
    uint32_t port_;        // bus/port number (informational)
    uint8_t  pad_[12];     // 32+8+4+4+4+12 = 64
};
static_assert(sizeof(UsbDevEntry) == 64);

struct UsbDevPage {
    uint32_t   page_;
    uint32_t   total_;
    uint32_t   count_;      // 0–3
    uint32_t   has_more_;
    UsbDevEntry entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(UsbDevPage) <= 256);

// ── Printer Queue ─────────────────────────────────────────────────────────────
// com.freebsdx.PrintQueue — live CUPS print job list.
// Compositor queries the CUPS IPP API for pending/active jobs.
//
// Flow:
//   1. xshell polls ListJobs every 5 s (paged, same pattern as processes).
//   2. User cancels a job → CancelJob → compositor calls cupsCancelJob2().
//   3. Compositor broadcasts QueueChanged when any job state changes.

enum class PrintOpcode : uint32_t {
    ListJobs     = 0x01, // uint32_t page → PrintJobPage
    CancelJob    = 0x02, // PrintCancelRequest →
    QueueChanged = 0x03, // broadcast (no payload — shell re-polls)
};

struct PrintJobEntry {
    char     printer_[32];  // printer display name
    char     document_[24]; // document / file name
    uint32_t job_id_;       // CUPS job id
    uint32_t pages_;        // total pages (0 = unknown)
    uint32_t status_;       // 0=pending, 1=held, 2=processing, 3=stopped
    uint32_t reserved_;
    // 32+24+4×4 = 72 bytes
};
static_assert(sizeof(PrintJobEntry) == 72);

struct PrintJobPage {
    uint32_t      page_;
    uint32_t      total_;
    uint32_t      count_;
    uint32_t      has_more_;
    PrintJobEntry entries_[2]; // 16 + 2×72 = 160 ≤ 256
};
static_assert(sizeof(PrintJobPage) <= 256);

struct PrintCancelRequest {
    uint32_t job_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(PrintCancelRequest) <= 256);

// ── Package Updates ───────────────────────────────────────────────────────────
// com.freebsdx.PkgUpdates — pending pkg(8) upgrades.
// Compositor runs `pkg version -l '<'` (rate-limited, cached 30 s).
// The list is information: the system's packages are upgraded with pkg(8). FreeBSD-X
// itself is checked and updated from here, by the root daemon (xsessiond runs
// freebsdx-update), from its own signed repository.
//
// Flow:
//   1. xshell polls ListUpdates every 30 s (paged).
//   2. Check → CheckNow, Update → InstallDesktop: started, answered with the state.
//   3. DesktopChanged is broadcast as it goes on, UpdatesChanged when it's done.

enum class PkgOpcode : uint32_t {
    ListUpdates     = 0x01, // uint32_t page → PkgUpdatePage
    // 0x02, 0x03: installing other packages, which never did anything.
    CheckNow        = 0x04, // (empty) → DesktopUpdateState
    UpdatesChanged  = 0x05, // broadcast (no payload — shell re-polls)
    GetDesktop      = 0x06, // (empty) → DesktopUpdateState
    InstallDesktop  = 0x07, // (empty) → DesktopUpdateState
    DesktopChanged  = 0x08, // broadcast: DesktopUpdateState
    LookDaily       = 0x09, // (empty) → DesktopUpdateState: CheckNow, if a day has passed since the last
};

enum class DesktopUpdate : uint32_t {
    Unknown = 0,   // not checked since the machine started
    UpToDate, Available, Checking, Installing,
    Restart,       // installed: the running desktop is still the old one
    Failed,        // note_ says why
};

struct DesktopUpdateState {
    DesktopUpdate state_;
    uint32_t      pad_;
    int64_t       when_;          // of the last check or install, seconds since 1970
    char          installed_[40];
    char          available_[40];
    char          note_[160];
};
static_assert(sizeof(DesktopUpdateState) == 256);

struct PkgUpdateEntry {
    char     name_[40];    // package name
    char     old_ver_[16]; // currently installed version
    char     new_ver_[16]; // available upgrade version
    uint8_t  pad_[8];      // 40+16+16+8 = 80 bytes
};
static_assert(sizeof(PkgUpdateEntry) == 80);

struct PkgUpdatePage {
    uint32_t      page_;
    uint32_t      total_;
    uint32_t      count_;
    uint32_t      has_more_;
    PkgUpdateEntry entries_[2]; // 16 + 2×80 = 176 ≤ 256
    int64_t        list_time_;  // how old pkg's list of versions is (0: there is none)
};
static_assert(sizeof(PkgUpdatePage) <= 256);

// ── Installing FreeBSD-X ──────────────────────────────────────────────────────
// com.freebsdx.Install — the live stick's installer app, and no other program. The answers
// go one to a message (a name and a value, install_run.h's readAnswers), then Start; the
// root helper (xinstalld, started by xsessiond) checks them all again and does the work.

enum class InstallOpcode : uint32_t {
    ListDisks   = 0x01, // uint32_t index → InstallDiskPage (index 0 looks again)
    Answer      = 0x02, // InstallAnswer (no reply)
    Start       = 0x03, // (empty) → InstallResult; the answers are forgotten either way
    GetProgress = 0x04, // (empty) → InstallProgress
    Cancel      = 0x05, // (empty, no reply)
    Log         = 0x06, // InstallLogAsk → InstallLogLine: the last lines of what was done
    FirstPerson = 0x07, // (empty) → InstallResult: who will use a computer nobody uses; the answers as for Start
};

struct InstallLogAsk {
    uint32_t index_;          // 0 reads them again; the rest are of the same reading
    uint32_t last_;           // how many of the last ones are wanted (200 at most)
};

struct InstallLogLine {
    uint32_t count_;
    uint32_t index_;
    char     text_[248];      // one line, cut at its end if it's longer
};
static_assert(sizeof(InstallLogLine) == 256);

struct InstallDiskPage {
    uint32_t can_install_;    // this is the live stick
    uint32_t count_;
    uint32_t index_;
    uint32_t bios_;           // a BIOS started the computer: it can't be installed on yet (can_install_ is 0)
    uint64_t bytes_;
    char     name_[32];       // "nda0"; the rest is empty past the last one
    char     why_not_[96];    // why it can't be chosen ("" if it can)
    char     model_[56];
    char     serial_[48];     // "" if it has none
};
static_assert(sizeof(InstallDiskPage) == 256);

struct InstallAnswer {
    char name_[24];
    char value_[232];
};
static_assert(sizeof(InstallAnswer) == 256);

struct InstallResult {
    uint32_t ok_;
    char     why_[252];
};
static_assert(sizeof(InstallResult) == 256);

enum class InstallState : uint32_t { Idle = 0, Running, Done, Failed, Cancelled };

struct InstallProgress {
    uint32_t state_;          // InstallState
    uint32_t percent_;
    char     say_[48];        // what it's doing
    char     error_[200];     // Failed: why
};
static_assert(sizeof(InstallProgress) == 256);

// ── Recovery ──────────────────────────────────────────────────────────────────
// com.freebsdx.Recovery — the Recovery app, and no other program; only where the computer
// started from its recovery partition. Look finds the installed system and who may manage
// it; Unlock takes the password of one of them; only then does the root helper (xrecoverd,
// started by xsessiond) do what Start asks. What Look and Unlock found is read row by row.

enum class RecoveryOpcode : uint32_t {
    Look        = 0x01, // (empty) → InstallResult
    Unlock      = 0x02, // RecoveryKey → InstallResult
    Row         = 0x03, // uint32_t index → RecoveryRow
    Start       = 0x04, // RecoveryAsk → InstallResult
    GetProgress = 0x05, // (empty) → InstallProgress
    Cancel      = 0x06, // (empty, no reply)
    OpenDisk    = 0x07, // RecoveryKey, its login empty → InstallResult: an encrypted disk's password; then Look again
};

struct RecoveryKey {
    char login_[64];
    char password_[192];
};
static_assert(sizeof(RecoveryKey) == 256);

enum class RecoveryRowKind : uint32_t { None = 0, Admin, Person, Env, EnvNow, Locked, Fresh };   // Locked: the disk is encrypted, and not open; Fresh: Reset can be done

struct RecoveryRow {
    uint32_t count_;
    uint32_t index_;
    uint32_t kind_;           // RecoveryRowKind; None past the last one
    uint32_t pad_;
    char     name_[136];      // a login name, or a boot environment's
    char     full_name_[104];
};
static_assert(sizeof(RecoveryRow) == 256);

enum class RecoveryWhat : uint32_t { GoBack = 0, Reinstall, Check, Password, Copy, Reset, Erase };   // Copy: somebody's files, to a stick that's open; Reset: the system as it was installed, people and their files kept; Erase: nothing kept

struct RecoveryAsk {
    uint32_t what_;           // RecoveryWhat
    char     name_[128];      // GoBack: the boot environment; Password, Copy: whose; Erase: "quick", or empty: written over too
    char     hash_[124];      // Password: its hash; Copy: the stick, "da0s1"
};
static_assert(sizeof(RecoveryAsk) == 256);

// ── ZFS Pool Health ───────────────────────────────────────────────────────────
// com.freebsdx.ZfsPools — live ZFS pool status via libzfs / zpool(8).
// Compositor calls zpool_open_all() and reads pool state, capacity, and scrub info.
// StartScrub triggers `zpool scrub <name>`.
//
// Flow:
//   1. xshell polls ListPools every 30 s (paged).
//   2. User clicks Scrub → StartScrub → compositor runs zpool scrub.
//   3. Compositor broadcasts PoolsChanged when pool state changes (import/export/scrub done).
//
// ZfsPoolEntry: uint64_t fields first to satisfy 8-byte alignment.

enum class ZfsOpcode : uint32_t {
    ListPools    = 0x01, // uint32_t page → ZfsPoolPage
    StartScrub   = 0x02, // ZfsScrubRequest →
    PoolsChanged = 0x03, // broadcast (no payload — shell re-polls)
};

struct ZfsPoolEntry {
    uint64_t used_bytes_;   // bytes used
    uint64_t total_bytes_;  // total pool capacity in bytes
    char     name_[32];     // pool name
    char     health_[12];   // "ONLINE", "DEGRADED", "FAULTED", "UNAVAIL"
    uint32_t scrub_pct_;    // scrub progress 0-100 (valid when scrubbing_==1)
    uint32_t scrubbing_;    // 1 = scrub in progress
    uint8_t  pad_[4];       // 8+8+32+12+4+4+4 = 72 bytes
};
static_assert(sizeof(ZfsPoolEntry) == 72);

struct ZfsPoolPage {
    uint32_t     page_;
    uint32_t     total_;
    uint32_t     count_;
    uint32_t     has_more_;
    ZfsPoolEntry entries_[3]; // 16 + 3×72 = 232 ≤ 256
};
static_assert(sizeof(ZfsPoolPage) <= 256);

struct ZfsScrubRequest {
    char    name_[64]; // pool name to scrub
    uint8_t pad_[192];
};
static_assert(sizeof(ZfsScrubRequest) == 256);

// ── Active Jails ──────────────────────────────────────────────────────────────
// com.freebsdx.Jails — FreeBSD jail list via jls(8) / libjail.
// Compositor calls jail_getv() to enumerate running jails.
// StopJail sends SIGTERM to the jail's init process and calls jail_remove().
//
// Flow:
//   1. xshell polls ListJails every 5 s (paged, alongside processes).
//   2. User stops a jail → StopJail → compositor calls jail_remove().
//   3. Compositor broadcasts JailsChanged when a jail starts or stops.

enum class JailOpcode : uint32_t {
    ListJails    = 0x01, // uint32_t page → JailPage
    StopJail     = 0x02, // JailStopRequest →
    JailsChanged = 0x03, // broadcast (no payload — shell re-polls)
};

struct JailEntry {
    uint32_t jid_;         // numeric jail ID
    char     hostname_[32]; // jail hostname
    char     ip_[20];      // primary IPv4 address
    uint32_t running_;     // 1 = running, 0 = dying
    uint8_t  pad_[4];      // 4+32+20+4+4 = 64 bytes
};
static_assert(sizeof(JailEntry) == 64);

struct JailPage {
    uint32_t  page_;
    uint32_t  total_;
    uint32_t  count_;
    uint32_t  has_more_;
    JailEntry entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(JailPage) <= 256);

struct JailStopRequest {
    uint32_t jid_;
    uint8_t  pad_[252];
};
static_assert(sizeof(JailStopRequest) <= 256);

// ── Kernel Modules ────────────────────────────────────────────────────────────
// com.freebsdx.KernelModules — loaded kernel module list via kldstat(2).
// Compositor enumerates kld_file via kldnext()/kldstat().
// UnloadModule calls kldunload(2); only permitted when refs_ == 0.
//
// Flow:
//   1. xshell polls ListModules every 30 s (paged, 3 per page).
//   2. User clicks Unload → UnloadModule → compositor calls kldunload().
//   3. Compositor broadcasts ModulesChanged when a module loads or unloads.

enum class KmodOpcode : uint32_t {
    ListModules    = 0x01, // uint32_t page → KmodPage
    UnloadModule   = 0x02, // KmodUnloadRequest →
    ModulesChanged = 0x03, // broadcast (no payload — shell re-polls)
};

struct KmodEntry {
    char     name_[40];   // module name (e.g. "drm.ko")
    uint32_t size_kb_;    // file size in KB
    uint32_t refs_;       // reference count (0 = safe to unload)
    uint32_t flags_;      // kld flags bitmask
    uint8_t  pad_[12];    // 40+4+4+4+12 = 64 bytes
};
static_assert(sizeof(KmodEntry) == 64);

struct KmodPage {
    uint32_t  page_;
    uint32_t  total_;
    uint32_t  count_;
    uint32_t  has_more_;
    KmodEntry entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(KmodPage) <= 256);

struct KmodUnloadRequest {
    char    name_[64]; // module name to unload
    uint8_t pad_[192];
};
static_assert(sizeof(KmodUnloadRequest) == 256);

// ── Update Channel ────────────────────────────────────────────────────────────
// com.freebsdx.UpdateChannel — system update ring selector.
// 0=Stable, 1=Beta. Compositor reads/writes /etc/freebsdx-update.conf.
// pending_count_ and pending_ver_ are populated by the update daemon on each
// channel change or scheduled check.
//
// Flow:
//   1. xshell calls GetChannel on connect → UpdateChannelState.
//   2. User picks Stable/Beta → SetChannel → compositor writes config, broadcasts
//      ChannelChanged (which also carries the new pending count).

enum class UpdateChannelOpcode : uint32_t {
    GetChannel     = 0x01, // → UpdateChannelState
    SetChannel     = 0x02, // UpdateChannelRequest →
    ChannelChanged = 0x03, // broadcast → UpdateChannelState
};

struct UpdateChannelState {
    uint32_t channel_;        // 0=Stable, 1=Beta
    uint32_t pending_count_;  // updates pending on current channel
    char     pending_ver_[32]; // newest pending version string, or ""
    char     channel_name_[16]; // "Stable" or "Beta"
    uint8_t  pad_[200];       // 4+4+32+16+200 = 256
};
static_assert(sizeof(UpdateChannelState) == 256);

struct UpdateChannelRequest {
    uint32_t channel_;
    uint8_t  pad_[252];
};
static_assert(sizeof(UpdateChannelRequest) <= 256);

// ── License & Support ─────────────────────────────────────────────────────────
// com.freebsdx.License — commercial license and support info.
// Compositor reads from /etc/freebsdx-license.conf (written by the installer).
// The compositor masks the full license key before sending — only last 4 chars
// are shown (XXXX-XXXX-XXXX-<last4>).
//
// Flow:
//   1. xshell calls GetInfo once on connect → LicenseState (no polling).
//   2. No mutation opcodes — changes go through the Settings app.

enum class LicenseOpcode : uint32_t {
    GetInfo = 0x01, // → LicenseState
};

struct LicenseState {
    char     license_key_[32]; // masked, e.g. "••••-••••-••••-A3F7"
    char     support_id_[16];  // short ID for support portal, e.g. "FBX-00123"
    char     tier_[16];        // "Standard", "Pro", "Enterprise"
    char     expiry_[12];      // ISO date "2027-12-31", or "Never"
    uint32_t seats_total_;     // licensed seat count (0 = unlimited)
    uint32_t seats_used_;      // currently activated seats
    uint8_t  pad_[172];        // 32+16+16+12+4+4+172 = 256
};
static_assert(sizeof(LicenseState) == 256);

// ── NTP / Time Sync ───────────────────────────────────────────────────────────
// com.freebsdx.NTP — network time synchronisation via ntpd(8) / chronyd(8).
// Compositor reads ntpq state via UNIX socket; toggling enabled_ starts/stops
// the ntpd service via rc.d.
//
// Flow:
//   1. xshell calls GetState on connect → NtpState.
//   2. User toggles → SetEnabled → compositor starts/stops ntpd, broadcasts StateChanged.
//   3. Compositor broadcasts StateChanged on stratum change or peer switch.

enum class NtpOpcode : uint32_t {
    GetState     = 0x01, // → NtpState
    SetEnabled   = 0x02, // NtpRequest →
    StateChanged = 0x03, // broadcast → NtpState
};

struct NtpState {
    uint32_t enabled_;       // 1 = ntpd running
    uint32_t synced_;        // 1 = clock synchronised (stratum reached)
    char     server_[48];    // active NTP server, e.g. "0.freebsd.pool.ntp.org"
    char     last_sync_[20]; // "2026-07-25 14:32:01" or ""
    int32_t  drift_ms_;      // signed drift in milliseconds
    uint8_t  pad_[176];      // 4+4+48+20+4+176 = 256
};
static_assert(sizeof(NtpState) == 256);

struct NtpRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(NtpRequest) <= 256);

// ── Boot Environments ─────────────────────────────────────────────────────────
// com.freebsdx.BootEnv — ZFS boot environment management via bectl(8).
// Compositor calls bectl_library functions (libbe) to list, activate, and
// delete boot environments.  The active BE cannot be deleted.
//
// Flow:
//   1. xshell polls ListBE every 30 s (paged, 3 per page).
//   2. User clicks Activate → ActivateBE → compositor calls bectl_activate().
//   3. User clicks Delete   → DeleteBE   → compositor calls bectl_destroy().
//   4. Compositor broadcasts BEChanged after any mutation.

enum class BeOpcode : uint32_t {
    ListBE     = 0x01, // uint32_t page → BePage
    ActivateBE = 0x02, // BeActionRequest →
    DeleteBE   = 0x03, // BeActionRequest →
    BEChanged  = 0x04, // broadcast (no payload — shell re-polls)
};

struct BeEntry {
    char     name_[40];    // BE name, e.g. "default", "14.2-RELEASE"
    char     created_[20]; // "2026-07-20 09:15"
    uint32_t active_;      // 1 = currently booted
    uint32_t next_boot_;   // 1 = activated for next boot
    uint8_t  pad_[4];      // 40+20+4+4+4 = 72 bytes
};
static_assert(sizeof(BeEntry) == 72);

struct BePage {
    uint32_t page_;
    uint32_t total_;
    uint32_t count_;
    uint32_t has_more_;
    BeEntry  entries_[3]; // 16 + 3×72 = 232 ≤ 256
};
static_assert(sizeof(BePage) <= 256);

struct BeActionRequest {
    char    name_[64]; // BE name to activate or delete
    uint8_t pad_[192];
};
static_assert(sizeof(BeActionRequest) == 256);

// ── Virtual Machine Manager ────────────────────────────────────────────────
// Flow:
//   1. Shell calls ListVMs (paged) on connect → VmPage per page.
//   2. User clicks Start/Stop → StartVM/StopVM → compositor delegates to
//      bhyvectl / VBoxManage via an rc-script helper.
//   3. VMChanged broadcast (no payload) fires on state transition; shell
//      re-polls to refresh state badges.

enum class VmOpcode : uint32_t {
    ListVMs   = 0x01, // uint32_t page → VmPage
    StartVM   = 0x02, // VmActionRequest →
    StopVM    = 0x03, // VmActionRequest →
    VMChanged = 0x04, // broadcast
};

struct VmEntry {
    char     name_[40];  // VM display name
    char     type_[8];   // "bhyve" or "vbox"
    uint32_t state_;     // 0=stopped, 1=running, 2=paused, 3=error
    uint32_t cpus_;      // vCPU count
    uint32_t ram_mb_;    // RAM in MB
    uint8_t  pad_[12];   // 40+8+4+4+4+12 = 72
};
static_assert(sizeof(VmEntry) == 72);

struct VmPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t count_;
    uint32_t has_more_;
    VmEntry  entries_[3]; // 16 + 3×72 = 232 ≤ 256
};
static_assert(sizeof(VmPage) <= 256);

struct VmActionRequest {
    char    name_[64]; // VM name to start or stop
    uint8_t pad_[192]; // 64+192 = 256
};
static_assert(sizeof(VmActionRequest) == 256);

// ── Container Manager ──────────────────────────────────────────────────────
// Flow:
//   1. Shell calls ListContainers (paged) on connect → ContainerPage per page.
//   2. User clicks Start/Stop → StartContainer/StopContainer → compositor
//      delegates to `podman start` / `podman stop` (rootless via user daemon).
//   3. ContainersChanged broadcast (no payload) fires on state change; shell
//      re-polls.

enum class ContainerOpcode : uint32_t {
    ListContainers    = 0x01, // uint32_t page → ContainerPage
    StartContainer    = 0x02, // ContainerActionRequest →
    StopContainer     = 0x03, // ContainerActionRequest →
    ContainersChanged = 0x04, // broadcast
};

struct ContainerEntry {
    char     id_[12];    // short container ID (first 12 chars)
    char     name_[24];  // container name
    char     image_[24]; // image name, truncated
    uint32_t state_;     // 0=stopped, 1=running, 2=paused, 3=error
    // 12+24+24+4 = 64 bytes
};
static_assert(sizeof(ContainerEntry) == 64);

struct ContainerPage {
    uint32_t       page_;
    uint32_t       total_;
    uint32_t       count_;
    uint32_t       has_more_;
    ContainerEntry entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(ContainerPage) <= 256);

struct ContainerActionRequest {
    char    id_[16];   // container ID
    char    name_[24]; // container name (fallback)
    uint8_t pad_[216]; // 16+24+216 = 256
};
static_assert(sizeof(ContainerActionRequest) == 256);

// ── System Information ─────────────────────────────────────────────────────
// One-shot fetch on shell connect — no broadcast, no polling.
// Compositor reads from sysctl, DMI tables, and /etc/os-release.

enum class SysInfoOpcode : uint32_t {
    GetInfo = 0x01, // → SysInfoState
};

struct SysInfoState {
    char     hostname_[32];   // system hostname
    char     os_version_[32]; // "FreeBSD 14.2-RELEASE-p3"
    char     cpu_model_[48];  // "AMD Ryzen 9 7950X"
    char     gpu_model_[40];  // "AMD Radeon RX 7900 XTX" (may be "N/A")
    uint32_t ram_total_mb_;   // total installed RAM in MB
    uint32_t cpu_cores_;      // physical CPU core count
    uint32_t uptime_secs_;    // seconds since boot
    char     serial_[20];     // DMI chassis serial or "N/A"
    uint8_t  pad_[72];        // 32+32+48+40+4+4+4+20+72 = 256
};
static_assert(sizeof(SysInfoState) == 256);

// ── Time Zone ──────────────────────────────────────────────────────────────
// Flow:
//   1. Shell calls GetTZ on connect → TimezoneState.
//   2. User clicks ‹/› → SetTZ with the new POSIX zone name → compositor
//      symlinks /etc/localtime and sets TZ env for running sessions.
//   3. TZChanged broadcast fires → shell refreshes display and local time.
//   Shell also re-polls GetTZ every 30 s to keep the local_time_ sub-label live.

enum class TimezoneOpcode : uint32_t {
    GetTZ     = 0x01, // → TimezoneState
    SetTZ     = 0x02, // TimezoneSetRequest →
    TZChanged = 0x03, // broadcast → TimezoneState
    SetHour12 = 0x04, // uint32_t: 1 = the clock goes to 12 (am, pm), 0 = to 24 → TimezoneState
};

struct TimezoneState {
    char    tz_name_[48];      // POSIX zone name, e.g. "America/New_York"
    char    display_name_[32]; // human label, e.g. "ET (UTC-5)"
    int32_t utc_offset_sec_;   // seconds east of UTC (negative = west)
    char    local_time_[12];   // current local time "HH:MM:SS"
    // The zone's rules themselves ("CET-1CEST,M3.5.0,M10.5.0/3"): an app in its sandbox can't
    // read the zone's file. Empty: the computer's own zone, or one without any.
    char    rules_[48];
    uint32_t hour12_;          // the clock goes to 12
    uint8_t pad_[108];
};
static_assert(sizeof(TimezoneState) == 256);

struct TimezoneSetRequest {
    char    tz_name_[48]; // POSIX zone name to activate
    uint8_t pad_[208];    // 48+208 = 256
};
static_assert(sizeof(TimezoneSetRequest) == 256);

// ── Language / Locale ──────────────────────────────────────────────────────
// The language the desktop's words are in: kept in the desktop folder's locale, given to
// the shell (and through it to the apps it opens) as FBX_LOCALE, and broadcast
// when Settings changes it. LANG is left alone (Terminal and its programs).
// Only these can be set:
inline constexpr const char* kDesktopLocales[] = {"en_US.UTF-8", "ko_KR.UTF-8"};
// The shell, told of another language, ends with this status and is started
// again at once (its words are made once, as it starts); the apps stay open.
inline constexpr int kShellExitForLanguage = 75;

enum class LocaleOpcode : uint32_t {
    GetLocale     = 0x01, // → LocaleState
    SetLocale     = 0x02, // LocaleSetRequest →
    LocaleChanged = 0x03, // broadcast → LocaleState
};

struct LocaleState {
    char    locale_[32];    // "en_US.UTF-8"
    char    lang_[16];      // "en"
    char    territory_[8];  // "US"
    char    encoding_[12];  // "UTF-8"
    uint8_t pad_[188];      // 68+188 = 256
};
static_assert(sizeof(LocaleState) == 256);

struct LocaleSetRequest {
    char    locale_[64];    // target locale string
    uint8_t pad_[192];      // 256
};
static_assert(sizeof(LocaleSetRequest) == 256);

// ── Disk Usage ─────────────────────────────────────────────────────────────
// Compositor walks the filesystem with fts(3) in a worker thread.  The shell
// issues a Scan request and displays stale GetResults until ScanComplete fires.

enum class DiskUsageOpcode : uint32_t {
    Scan         = 0x01, // DiskUsageScanRequest → (async; ScanComplete when done)
    GetResults   = 0x02, // uint32_t page → DiskUsagePage (sorted by size desc)
    ScanComplete = 0x03, // broadcast (no payload)
};

struct DiskUsageEntry {
    char     path_[48];      // directory path (absolute, NUL-terminated)
    uint64_t size_bytes_;    // total size including subdirectories
    uint32_t pct_of_total_;  // percentage of scan root size (0-100)
    uint8_t  pad_[4];        // 48+8+4+4 = 64
};
static_assert(sizeof(DiskUsageEntry) == 64);

struct DiskUsagePage {
    uint32_t       page_;
    uint32_t       total_;
    uint32_t       count_;
    uint32_t       has_more_;
    DiskUsageEntry entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(DiskUsagePage) <= 256);

struct DiskUsageScanRequest {
    char    path_[64];  // root path to scan (e.g. "/", "/home/user")
    uint8_t pad_[192];  // 64+192 = 256
};
static_assert(sizeof(DiskUsageScanRequest) == 256);

// ── System Log ─────────────────────────────────────────────────────────────
// com.freebsdx.SysLog — tail recent kernel and service log entries.

enum class SysLogOpcode : uint32_t {
    GetEntries = 0x01, // SysLogRequest → SysLogPageFlat stream
    LogAdded   = 0x02, // broadcast: SysLogPageFlat (newest entry)
};

struct SysLogRequest {
    uint32_t page_;
    uint32_t level_mask_; // bitmask: 1=emerg … 64=info; 0=all
    uint8_t  pad_[248];   // 8+248 = 256
};
static_assert(sizeof(SysLogRequest) == 256);

struct SysLogPageFlat {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    uint32_t timestamp_;
    uint32_t level_;       // syslog severity 0–7
    char     facility_[24];
    char     message_[208]; // 24 (6×u32) + 24 + 208 = 256
};
static_assert(sizeof(SysLogPageFlat) == 256);

// ── USB Devices ────────────────────────────────────────────────────────────
// com.freebsdx.UsbDevice — enumerate attached USB devices and eject storage.

enum class UsbDeviceOpcode : uint32_t {
    ListDevices   = 0x01, // uint32_t page → UsbDevicePage
    Eject         = 0x02, // UsbDeviceRequest{device_id_} → UsbEjectResult
    DeviceChanged = 0x03, // broadcast (no payload — shell re-fetches)
};

struct UsbDeviceDetailPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    uint32_t device_id_;
    uint32_t vendor_id_;
    uint32_t product_id_;
    uint32_t class_;       // USB device class (0x08=mass storage)
    uint32_t ejectable_;
    char     product_[64];
    char     manufacturer_[48];
    uint8_t  pad_[100];    // 36+64+48+100 = 248 ≤ 256
};
static_assert(sizeof(UsbDeviceDetailPage) <= 256);

struct UsbDeviceRequest {
    uint32_t device_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(UsbDeviceRequest) == 256);

// ── Scheduled Backups ─────────────────────────────────────────────────────
// com.freebsdx.Backup — list backup jobs, query status, trigger manual run.

enum class BackupOpcode : uint32_t {
    ListJobs        = 0x01, // uint32_t page → BackupJobPage
    RunJob          = 0x02, // BackupJobRequest → ack
    JobStateChanged = 0x03, // broadcast (no payload — shell re-fetches)
};

struct BackupJobPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    char     name_[48];        // job display name
    char     last_run_[24];    // "2026-07-31 14:32" or ""
    char     next_run_[24];    // "2026-08-01 02:00" or "Manual"
    uint32_t status_;          // 0=idle/ok, 1=running, 2=failed
    char     id_[32];          // stable opaque job id
    uint8_t  pad_[108];        // 16+48+24+24+4+32+108 = 256
};
static_assert(sizeof(BackupJobPage) == 256);

struct BackupJobRequest {
    char     id_[32];
    uint8_t  pad_[224];  // 32+224 = 256
};
static_assert(sizeof(BackupJobRequest) == 256);

// ── Login Items ──────────────────────────────────────────────────────────────
// com.freebsdx.LoginItems — apps launched at login; each can be toggled on/off.
//
// Flow:
//   1. Shell calls ListItems(page) → paged LoginItemPage.
//   2. User taps a row → SetItem(LoginItemRequest) → ack + broadcast (flips
//      enabled_ for that app).
//   3. Compositor broadcasts ItemsChanged (no payload — shell re-fetches).

enum class LoginItemOpcode : uint32_t {
    ListItems    = 0x01, // uint32_t page → LoginItemPage
    SetItem      = 0x02, // LoginItemRequest → ack + broadcast
    ItemsChanged = 0x03, // broadcast (no payload — shell re-fetches)
};

struct LoginItemPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    char     app_name_[64];
    uint32_t enabled_;    // 1 = launches at login
    uint8_t  pad_[172];   // 16+64+4+172 = 256
};
static_assert(sizeof(LoginItemPage) == 256);

struct LoginItemRequest {
    char     app_name_[64];
    uint32_t enabled_;
    uint8_t  pad_[188]; // 64+4+188 = 256
};
static_assert(sizeof(LoginItemRequest) == 256);

// ── Optimized Storage ────────────────────────────────────────────────────────
// com.freebsdx.OptStorage — auto-offload rarely-used files when disk gets tight.
// Toggle + free-space target, mirrors the TrueTone state pattern.

enum class OptStorageOpcode : uint32_t {
    GetState     = 0x01, // → OptStorageState
    SetState     = 0x02, // OptStorageRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: OptStorageState
};

struct OptStorageState {
    uint32_t enabled_;        // 1 = auto-offload active
    uint32_t target_pct_;     // 0-100, free-space target that triggers offload
    uint32_t reclaimable_mb_; // display-only: how much could be freed right now
    uint8_t  pad_[244];       // 4+4+4+244 = 256
};
static_assert(sizeof(OptStorageState) == 256);

struct OptStorageRequest {
    uint32_t enabled_;
    uint32_t target_pct_;
    uint8_t  pad_[248]; // 4+4+248 = 256
};
static_assert(sizeof(OptStorageRequest) == 256);

}  // namespace fbx::shared
