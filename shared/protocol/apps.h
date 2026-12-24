#pragma once

// XBus services: personal data services for apps: calendar, contacts, notes, media, weather…
// Part of shared/protocol.h (review #10), which includes every part.

#include "shared/protocol/core.h"

namespace fbx::shared {

// ─── Bookmarks ────────────────────────────────────────────────────────────────
// com.freebsdx.Bookmarks — persistent bookmark store in the Browser's data folder (shared/app_data.h).
//
enum class BookmarkOpcode : uint32_t {
    Add          = 0x01, // BookmarkRequest → ack
    Remove       = 0x02, // BookmarkRequest (url_ used as key) → ack
    List         = 0x03, // page index in payload[0..3] → one BookmarkPage
    BookmarkPage = 0x04, // compositor → client: one page of results
    Clear        = 0x05, // remove all bookmarks → ack
};

struct BookmarkPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;   // 1 if more pages exist after this one
    char     title_[60];
    char     url_[124];
    uint8_t  pad_[56];
};
static_assert(sizeof(BookmarkPage) == 256);

struct BookmarkRequest {
    char     title_[60];
    char     url_[192];
    uint8_t  pad_[4];
};
static_assert(sizeof(BookmarkRequest) == 256);

// ─── Calendar ─────────────────────────────────────────────────────────────────
// com.freebsdx.Calendar — the user's events, in the Calendar's data folder.
//
// A whole event (shared/personal_data.h: long texts, how it repeats) travels as text in
// shared memory that comes with the message. The fixed structs hold what a small list
// shows: one day an event is on, its texts cut to fit.
//
enum class CalendarOpcode : uint32_t {
    AddEvent    = 0x01, // CalendarEvent, or (with memory) the whole event → CalendarSaved
    UpdateEvent = 0x02, // CalendarChange + memory: the whole event → CalendarSaved
    DeleteEvent = 0x03, // CalendarChange → CalendarSaved
    ListEvents  = 0x04, // CalendarListRequest → CalendarEventPage stream
    EventPage   = 0x05, // compositor → client: one event per page
    ImportIcs   = 0x06, // CalendarImportRequest (path) → CalendarImportResult
    EventReminder = 0x07, // compositor → client broadcast: upcoming event
    EventsIn    = 0x08, // CalendarDays → CalendarSaved (id_: how many) + memory: the whole
                        // events, each with "on=" the day, one for every day they're on
    ExportIcs   = 0x09, // → CalendarSaved (id_: how many) + memory: an .ics file
    Changed     = 0x0A, // compositor → client broadcast: look again
};

// Which event, and of one that repeats whether only the time on that day is meant: that
// one is then an event of its own (or gone), and the others stay as they are.
struct CalendarChange {
    uint32_t id_;
    uint32_t only_day_;      // 1 = only the one on day_
    int32_t  day_;           // the day it was seen on, in days since 1970-01-01: put on another,
                             // a whole series goes as much later or earlier
    uint8_t  pad_[244];
};
static_assert(sizeof(CalendarChange) == 256);

struct CalendarDays {
    int32_t from_, to_;      // days since 1970-01-01, both included; at most 400
    uint8_t pad_[248];
};
static_assert(sizeof(CalendarDays) == 256);

struct CalendarSaved {
    uint32_t id_;            // 0: there's no such event
    uint32_t ok_;            // 1 = done, and on the disk
    uint8_t  pad_[248];
};
static_assert(sizeof(CalendarSaved) == 256);

// A short event to add (one day, no repeat).
struct CalendarEvent {
    uint32_t id_;            // 4  — 0 for new events; server fills on add
    uint16_t year_;          // 2
    uint8_t  month_;         // 1  (1–12)
    uint8_t  day_;           // 1  (1–31)
    uint8_t  hour_;          // 1  (0–23)
    uint8_t  minute_;        // 1  (0–59)
    uint8_t  end_hour_;      // 1  (0–23)
    uint8_t  end_minute_;    // 1  (0–59)
    uint16_t reminder_min_;  // 2  — minutes before event; 0 = no reminder (but see flags_)
    uint8_t  all_day_;       // 1  — 1 if all-day event
    uint8_t  flags_;         // 1  — kCalendarRemindAtStart (kCalendarByAssistant is the compositor's)
    char     title_[80];     // 80
    char     description_[80]; // 80
    char     location_[32];  // 32
    uint8_t  pad_[48];       // 48 → total 256
};
static_assert(sizeof(CalendarEvent) == 256);

// CalendarEvent and CalendarEventPage flags_.
// A reminder at the time it starts ("Now: …"), with reminder_min_ 0.
constexpr uint8_t kCalendarRemindAtStart = 1u << 0;
// The Assistant added it. Only the compositor sets this (whatever an AddEvent says), and
// the Assistant may move or delete only events that have it.
constexpr uint8_t kCalendarByAssistant = 1u << 1;
// It repeats (CalendarEventPage: repeat_ says how). Each of its days is a page of its own,
// with the same event_id_.
constexpr uint8_t kCalendarRepeats = 1u << 2;

// Returned by ListEvents (one page per event).
struct CalendarEventPage {
    uint32_t page_;          // 4
    uint32_t total_;         // 4
    uint32_t valid_;         // 4  — 1 if this page contains an event
    uint32_t event_id_;      // 4
    uint16_t year_;          // 2
    uint8_t  month_;         // 1
    uint8_t  day_;           // 1
    uint8_t  hour_;          // 1
    uint8_t  minute_;        // 1
    uint8_t  end_hour_;      // 1
    uint8_t  end_minute_;    // 1
    uint16_t reminder_min_;  // 2
    uint8_t  all_day_;       // 1
    uint8_t  flags_;         // 1  — kCalendarRemindAtStart, kCalendarByAssistant, kCalendarRepeats
    char     title_[60];     // 60
    char     description_[80]; // 80
    char     location_[32];  // 32
    char     repeat_[48];    // 48 — "Every week on Mon", cut to fit; "" if it doesn't repeat
    uint8_t  pad_[8];        // 8 → total 256
};
static_assert(sizeof(CalendarEventPage) == 256);

struct CalendarListRequest {
    uint16_t year_;   // 0 = all years
    uint8_t  month_;  // 0 = all months
    uint8_t  pad0_;
    uint32_t page_;
    uint8_t  pad_[248];
};
static_assert(sizeof(CalendarListRequest) == 256);

struct CalendarImportRequest {
    char    path_[252];
    uint8_t pad_[4];
};
static_assert(sizeof(CalendarImportRequest) == 256);

struct CalendarImportResult {
    uint32_t imported_;  // number of events successfully imported
    uint32_t simplified_; // of them, those that are here less than they were (a rule or
                          // a length Calendar doesn't have): their first day only
    uint8_t  pad_[248];
};
static_assert(sizeof(CalendarImportResult) == 256);

// ─── Camera ───────────────────────────────────────────────────────────────
// com.freebsdx.Camera — V4L2 webcam control and capture portal.
enum class CameraOpcode : uint32_t {
    ListDevices    = 0x01, // → paged CameraDevicePage
    Open           = 0x02, // CameraOpenRequest → CameraState
    Close          = 0x03, // → CameraState (open_=0)
    CaptureStill   = 0x04, // CameraStillRequest → CameraStillResult
    StartRecording = 0x05, // CameraRecordRequest → ok (CameraState recording_=1)
    StopRecording  = 0x06, // → CameraRecordResult
    DeviceChanged  = 0x07, // broadcast: device hotplug
    Preview        = 0x08, // → CameraState, with a pipe of live pictures (see below)
};

// Preview's reply, and StartRecording's, carry a pipe to read from: RGBA frames of this
// size, one after the other, until another use of the camera ends it. Keep reading:
// while recording, one program writes both the pictures and the file.
// CaptureStill's reply carries the photo it saved, open to read.
inline constexpr uint32_t kCameraPreviewWidth = 640, kCameraPreviewHeight = 480;

struct CameraDevice {     // 256 bytes
    char     path_[32];   // "/dev/video0"
    char     name_[64];   // VIDIOC_QUERYCAP card name
    uint32_t width_;      // default/max width
    uint32_t height_;     // default/max height
    uint8_t  pad_[152];
};
static_assert(sizeof(CameraDevice) == 256);

struct CameraDevicePage {   // 256 bytes
    uint32_t     page_;
    uint32_t     total_;
    uint32_t     valid_;     // 1 if device_ is populated
    uint32_t     has_more_;
    char         path_[32];  // device path (duplicate for quick scan)
    char         name_[64];  // device name
    uint32_t     width_;
    uint32_t     height_;
    uint8_t      pad_[136];
};
static_assert(sizeof(CameraDevicePage) == 256);

struct CameraOpenRequest {  // 256 bytes
    char     path_[32];     // "/dev/video0"
    uint32_t width_;        // 0 = use default (640)
    uint32_t height_;       // 0 = use default (480)
    uint8_t  pad_[216];
};
static_assert(sizeof(CameraOpenRequest) == 256);

struct CameraState {        // 256 bytes
    uint32_t open_;
    char     path_[32];
    uint32_t width_;
    uint32_t height_;
    uint32_t recording_;
    char     record_path_[184];
    uint8_t  pad_[24];
};
static_assert(sizeof(CameraState) == 256);

struct CameraStillRequest { // 256 bytes
    char     output_dir_[224]; // save directory; empty = ~/Pictures
    uint8_t  pad_[32];
};
static_assert(sizeof(CameraStillRequest) == 256);

struct CameraStillResult {  // 256 bytes
    uint32_t success_;
    char     path_[252];    // saved file path
};
static_assert(sizeof(CameraStillResult) == 256);

struct CameraRecordRequest { // 256 bytes
    char     output_dir_[224]; // save directory; empty = ~/Videos
    uint8_t  pad_[32];
};
static_assert(sizeof(CameraRecordRequest) == 256);

struct CameraRecordResult { // 256 bytes
    uint32_t success_;
    char     path_[252];
};
static_assert(sizeof(CameraRecordResult) == 256);

// ─── Contacts / Address Book (com.freebsdx.Contacts) ──────────────────────────
// Personal contact storage with vCard (.vcf) import.
// Persistence: the Contacts data folder (shared/app_data.h).
//
// A whole contact (shared/personal_data.h: every number and address) travels as text in
// shared memory that comes with the message; ContactEntry holds what a small list shows,
// cut to fit, with the first number and address.

enum class ContactsOpcode : uint32_t {
    Add            = 0x01,  // memory: the contact           → ContactsStatusResponse (id_)
    Update         = 0x02,  // memory: the contact (its id)  → ContactsStatusResponse (id_)
    Delete         = 0x03,  // ContactsIdRequest             → ContactsStatusResponse
    Get            = 0x04,  // ContactsIdRequest             → ContactEntry
    List           = 0x05,  // ContactsPageRequest           → ContactsListPage
    Search         = 0x06,  // ContactsSearchRequest         → ContactsListPage
    ImportVCard    = 0x07,  // a file, or ContactsImportRequest → ContactsStatusResponse
    ContactChanged = 0x08,  // broadcast: added/updated/deleted
    ListAll        = 0x09,  // → ContactsStatusResponse + memory: all of them
    ExportVCard    = 0x0A,  // ContactsIdRequest (0 = all)   → ContactsStatusResponse + memory: a .vcf file
};

// One contact record — fits as a ListPage entry (240 bytes leaves 16 for header).
struct ContactEntry {             // 240 bytes
    uint32_t id_;                 // 4  — 0 = new; server assigns on Add
    char     first_name_[32];     // 32
    char     last_name_[32];      // 32
    char     email_[64];          // 64
    char     phone_[24];          // 24
    char     organization_[40];   // 40
    char     notes_[40];          // 40
    uint8_t  _pad[4];             // 4
};
static_assert(sizeof(ContactEntry) == 240);

// Paged list / search response (one contact per page).
struct ContactsListPage {         // 256 bytes
    uint32_t     page_;           // 4
    uint32_t     total_;          // 4
    uint32_t     has_more_;       // 4
    uint32_t     valid_;          // 4
    ContactEntry entry_;          // 240
};
static_assert(sizeof(ContactsListPage) == 256);

// Delete / Get by id.
struct ContactsIdRequest {        // 256 bytes
    uint32_t id_;
    uint8_t  _pad[252];
};
static_assert(sizeof(ContactsIdRequest) == 256);

// List page request.
struct ContactsPageRequest {      // 256 bytes
    uint32_t page_;
    uint8_t  _pad[252];
};
static_assert(sizeof(ContactsPageRequest) == 256);

// Search with optional pagination (re-send query with each page).
struct ContactsSearchRequest {    // 256 bytes
    uint32_t page_;               // 4
    char     query_[252];         // 252 — substring across name/email/org/phone
};
static_assert(sizeof(ContactsSearchRequest) == 256);

// Import contacts from a .vcf file path.
struct ContactsImportRequest {    // 256 bytes
    char path_[256];
};
static_assert(sizeof(ContactsImportRequest) == 256);

// Response to Add/Update/Delete/ImportVCard.
struct ContactsStatusResponse {   // 256 bytes
    uint32_t success_;    // 1 = ok
    uint32_t count_;      // how many: imported, left, in the memory
    uint32_t id_;         // which, after Add and Update; 0: there's no such contact
    uint8_t  _pad[244];
};
static_assert(sizeof(ContactsStatusResponse) == 256);

// ─── Notes / Quick-note scratchpad ────────────────────────────────────────────
// Service name: "com.freebsdx.Notes"
// A whole note (up to 1 MB, shared/personal_data.h) travels as text in shared memory that
// comes with the message; NoteEntry holds what a small card shows, cut to fit.
// Persistence: the Notes data folder, notes/<id>.note.
// Colors: 0=default, 1=yellow, 2=green, 3=blue, 4=pink.

enum class NotesOpcode : uint32_t {
    Add         = 0x01,  // memory: the note                             → NotesStatusResponse
    Update      = 0x02,  // memory: the note (its id)                    → NotesStatusResponse
    Delete      = 0x03,  // payload: NotesIdRequest                      → NotesStatusResponse
    Get         = 0x04,  // payload: NotesIdRequest                      → NotesStatusResponse + memory: the note
    List        = 0x05,  // payload: NotesPageRequest                    → NotesListPage
    Search      = 0x06,  // payload: NotesSearchRequest                  → NotesListPage
    Pin         = 0x07,  // payload: NotesIdRequest                      → NotesStatusResponse
    Unpin       = 0x08,  // payload: NotesIdRequest                      → NotesStatusResponse
    ListAll     = 0x09,  // payload: NotesSearchRequest ("" = all)       → NotesStatusResponse (id_: how many)
                         //   + memory: the notes, of each body only the line to show in a list
    NoteChanged = 0xFF   // broadcast: no payload
};

struct NoteEntry {       // 240 bytes — embedded in NotesListPage
    uint32_t id_;        //   4
    uint32_t created_;   //   4  (unix timestamp)
    uint32_t modified_;  //   4  (unix timestamp)
    uint8_t  pinned_;    //   1
    uint8_t  color_;     //   1  (0–4)
    uint8_t  _pad[2];    //   2
    char     title_[60]; //  60
    char     body_[164]; // 164
                         // = 240
};
static_assert(sizeof(NoteEntry) == 240);

struct NotesListPage {   // 256 bytes
    uint32_t  page_;
    uint32_t  has_more_;
    uint32_t  total_;
    uint32_t  count_;    // 0 or 1
    NoteEntry entry_;
};
static_assert(sizeof(NotesListPage) == 256);

struct NotesIdRequest {  // 256 bytes
    uint32_t id_;
    uint8_t  _pad[252];
};
static_assert(sizeof(NotesIdRequest) == 256);

struct NotesPageRequest { // 256 bytes
    uint32_t page_;
    uint8_t  _pad[252];
};
static_assert(sizeof(NotesPageRequest) == 256);

struct NotesSearchRequest { // 256 bytes
    uint32_t page_;
    char     query_[252];
};
static_assert(sizeof(NotesSearchRequest) == 256);

struct NotesStatusResponse { // 256 bytes
    uint32_t success_;   // 1 = done, and on the disk
    uint32_t id_;        // which; 0: there's no such note
    uint8_t  _pad[248];
};
static_assert(sizeof(NotesStatusResponse) == 256);

// ── Weather ───────────────────────────────────────────────────────────────────
// Service name: "com.freebsdx.Weather"
// Source: wttr.in JSON API (no API key required).

enum class WeatherOpcode : uint32_t {
    GetCurrent   = 0x01, // → compositor: respond with WeatherCondition
    GetForecast  = 0x02, // → compositor: respond with paged WeatherForecastPage
    SetLocation  = 0x03, // → compositor: change city, trigger re-fetch
    Report       = 0x04, // Weather alone: WeatherReportRequest → WeatherReportReply (+ fd: wttr.in's
                         // own JSON, for the app to read in its sandbox)
    WeatherChanged = 0xFF, // broadcast: new conditions available
};

struct WeatherCondition { // 256 bytes
    char     city_[48];       //  48
    char     condition_[48];  //  48 → 96
    char     icon_[8];        //   8 → 104  (UTF-8 emoji, e.g. "⛅")
    char     wind_dir_[8];    //   8 → 112  (e.g. "NW")
    int32_t  temp_c_;         //   4 → 116
    int32_t  temp_f_;         //   4 → 120
    int32_t  feels_c_;        //   4 → 124
    uint32_t humidity_;       //   4 → 128  (percent)
    uint32_t wind_kph_;       //   4 → 132
    uint32_t uv_index_;       //   4 → 136
    uint8_t  _pad[120];       // 120 → 256
};
static_assert(sizeof(WeatherCondition) == 256);

struct WeatherForecastDay { // 240 bytes — embedded in WeatherForecastPage
    char    date_[16];        //  16
    char    condition_[48];   //  48 → 64
    char    icon_[8];         //   8 → 72
    int32_t max_c_;           //   4 → 76
    int32_t min_c_;           //   4 → 80
    int32_t max_f_;           //   4 → 84
    int32_t min_f_;           //   4 → 88
    uint8_t _pad[152];        // 152 → 240
};
static_assert(sizeof(WeatherForecastDay) == 240);

struct WeatherForecastPage { // 256 bytes
    uint32_t         page_;      // 0=today, 1=tomorrow, 2=day-after
    uint32_t         has_more_;
    uint32_t         total_;     // always 3
    uint32_t         count_;     // 0 or 1
    WeatherForecastDay day_;
};
static_assert(sizeof(WeatherForecastPage) == 256);

struct WeatherSetLocationRequest { // 256 bytes
    char city_[256];
};
static_assert(sizeof(WeatherSetLocationRequest) == 256);

struct WeatherReportRequest { // 256 bytes
    uint32_t fresh_;         // 1: the user asked again: no older than a minute
    char     city_[252];     // "": the desktop's own place
};
static_assert(sizeof(WeatherReportRequest) == 256);

struct WeatherReportReply { // 256 bytes
    int64_t  when_;          // when it was fetched; 0: there's none
    uint32_t old_;           // 1: a newer one was asked for, and didn't come
    uint32_t pad_;
    char     city_[240];     // as asked for, or the desktop's ("auto": where this computer seems to be)
};
static_assert(sizeof(WeatherReportReply) == 256);

struct WeatherStatusResponse { // 256 bytes
    uint32_t success_;
    char     message_[252];
};
static_assert(sizeof(WeatherStatusResponse) == 256);

// ─── Terminal Multiplexer (com.freebsdx.Terminal) ─────────────────────────────
// tmux-style session management.  PTYs live in the compositor TerminalService.
//
// Typical flow:
//   app → CreateSession("name", cols, rows) → TerminalSessionReady(id, name)
//   app → AttachSession(id)                 → TerminalSessionReady(id)   (ACK)
//   service → OutputChunk(id, data) broadcast (to all clients attached to id)
//   app → SendInput(id, data)
//   app → ResizeSession(id, cols, rows)
//   app → RenameSession(id, "newname")
//   app → DetachSession(id)                 → keeps PTY running
//   app → DestroySession(id)                → kills PTY
//   app → ListSessions(page)                → TerminalListPage
//   service → SessionChanged broadcast      → any app refresh its session list

enum class TerminalOpcode : uint32_t {
    CreateSession  = 0x01,  // app→service: fork a new PTY session
    DestroySession = 0x02,  // app→service: kill PTY and remove session
    ListSessions   = 0x03,  // app→service: enumerate running sessions
    AttachSession  = 0x04,  // app→service: subscribe to OutputChunk for id
    DetachSession  = 0x05,  // app→service: unsubscribe (session keeps running)
    RenameSession  = 0x06,  // app→service: change session display name
    ResizeSession  = 0x07,  // app→service: update PTY dimensions
    SendInput      = 0x08,  // app→service: bytes to feed into PTY stdin
    OutputChunk    = 0x09,  // service→app broadcast: PTY stdout/stderr bytes
    SessionChanged = 0x0A,  // service broadcast: session list changed
    SessionReady   = 0x0B,  // service→app response to Create/Attach
    OpenUrl        = 0x0C,  // app→service: a web address clicked in the terminal, opened
                            // with fbx-open; in the payload (NUL-ended), or in a shared-
                            // memory file sent with it when longer
};

// Request for CreateSession.  256 bytes.
struct TerminalCreateRequest {
    char     name_[60];     // 60 — display name; empty = auto "session-N"
    uint16_t cols_;         //  2 — initial PTY width  (default 80)
    uint16_t rows_;         //  2 — initial PTY height (default 24)
    uint8_t  pad_[192];     // 192
};
static_assert(sizeof(TerminalCreateRequest) == 256);

// Response to CreateSession / AttachSession.  256 bytes.
struct TerminalSessionReady {
    uint32_t id_;           //  4 — 0 = failure
    uint32_t success_;      //  4 — 1 = ok
    char     name_[60];     // 60
    uint8_t  pad_[188];     // 188
};
static_assert(sizeof(TerminalSessionReady) == 256);

// One entry in the session list.  64 bytes.
struct TerminalSessionEntry {
    uint32_t id_;           //  4
    char     name_[44];     // 44
    uint32_t created_;      //  4 — unix timestamp
    uint32_t last_active_;  //  4 — unix timestamp
    uint8_t  attached_;     //  1 — 1 if ≥1 client currently attached
    uint8_t  pad_[7];       //  7
};
static_assert(sizeof(TerminalSessionEntry) == 64);

// List page: up to 3 entries per message.  208 bytes ≤ 256.
struct TerminalListPage {
    uint32_t count_;        //  4 — entries in this page (0–3)
    uint32_t page_;         //  4 — zero-based page index
    uint32_t has_more_;     //  4 — 1 if more pages exist
    uint32_t total_;        //  4 — total session count
    TerminalSessionEntry entries_[3]; // 192
};
static_assert(sizeof(TerminalListPage) <= 256);

// Generic single-id request (AttachSession, DetachSession, DestroySession,
// ListSessions uses page in session_id_ field).  256 bytes.
struct TerminalSessionIdRequest {
    uint32_t session_id_;   //  4 — session id (or page number for ListSessions)
    uint8_t  pad_[252];     // 252
};
static_assert(sizeof(TerminalSessionIdRequest) == 256);

// Raw bytes to/from the PTY.  256 bytes (max 248 bytes of data per message).
struct TerminalDataChunk {
    uint32_t session_id_;   //  4
    uint32_t size_;         //  4 — number of valid bytes in data_
    uint8_t  data_[248];    // 248
};
static_assert(sizeof(TerminalDataChunk) == 256);

// Resize PTY.  256 bytes.
struct TerminalResizeRequest {
    uint32_t session_id_;   //  4
    uint16_t cols_;         //  2
    uint16_t rows_;         //  2
    uint8_t  pad_[248];     // 248
};
static_assert(sizeof(TerminalResizeRequest) == 256);

// Rename session.  256 bytes.
struct TerminalRenameRequest {
    uint32_t session_id_;   //  4
    char     name_[60];     // 60
    uint8_t  pad_[192];     // 192
};
static_assert(sizeof(TerminalRenameRequest) == 256);

// ─── Location Services ───────────────────────────────────────────────────────
// com.freebsdx.LocationServices — per-user location access toggle.
//
// Flow:
//   1. xshell calls GetState on connect.
//   2. SetEnabled=0: compositor revokes all pending location grants.
//   3. requesting_count_ reflects how many apps have an active location grant.
//   4. last_app_ is the display name of the most-recent requester.
//   5. StateChanged broadcast fires on enable/disable or grant changes.

enum class LocationOpcode : uint32_t {
    GetState      = 0x01, // → LocationState
    SetEnabled    = 0x02, // LocationEnableRequest → ack + broadcast
    StateChanged  = 0x03, // broadcast: LocationState
    ListApps      = 0x04, // uint32_t page → LocationAppPage
    SetAppPolicy  = 0x05, // LocationAppPolicyRequest → ack
    PolicyChanged = 0x06, // broadcast (no payload — shell re-fetches app list)
};

struct LocationState {
    uint32_t enabled_;           // 1 = location services on
    uint32_t requesting_count_;  // number of apps currently holding a grant
    char     last_app_[32];      // display name of most-recent requester
    uint8_t  pad_[216];          // 4+4+32+216 = 256
};
static_assert(sizeof(LocationState) == 256);

struct LocationEnableRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(LocationEnableRequest) <= 256);

// ── Location Services (per-app precision extension) ───────────────────────
// Extends the existing com.freebsdx.Location service with per-app controls.

struct LocationAppPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    char     identifier_[64]; // bundle id
    char     name_[60];       // display name
    uint32_t precision_;      // 0=off, 1=approximate, 2=precise
    uint8_t  pad_[112];       // 16+64+60+4+112 = 256
};
static_assert(sizeof(LocationAppPage) == 256);

struct LocationAppPolicyRequest {
    char     identifier_[64]; // bundle id
    uint32_t precision_;      // 0=off, 1=approximate, 2=precise
    uint8_t  pad_[188];       // 64+4+188 = 256
};
static_assert(sizeof(LocationAppPolicyRequest) == 256);

// ── Reminders ─────────────────────────────────────────────────────────────
// com.freebsdx.Reminder — list upcoming/overdue reminders and mark done.

enum class ReminderOpcode : uint32_t {
    ListReminders    = 0x01, // uint32_t page → ReminderPage
    CompleteReminder = 0x02, // ReminderActionRequest → ack
    ReminderChanged  = 0x03, // broadcast (no payload — shell re-fetches)
};

struct ReminderPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    char     id_[32];       // stable opaque id
    char     title_[80];    // reminder text
    char     due_[24];      // "2026-08-01 09:00" or ""
    uint32_t overdue_;      // 1 = past due time
    uint8_t  pad_[100];     // 16+32+80+24+4+100 = 256
};
static_assert(sizeof(ReminderPage) == 256);

struct ReminderActionRequest {
    char     id_[32];
    uint8_t  pad_[224]; // 32+224 = 256
};
static_assert(sizeof(ReminderActionRequest) == 256);

// ─── com.freebsdx.WebData — the Browser's bookmarks and history ──────────────────────────
// Kept by the compositor (the Browser's data folder), for the browser and xwebview only. Texts go
// in a memory object: "<url>\n<title>\n" to send; lines of tab-separated fields back.
enum class WebDataOpcode : uint32_t {
    // memory "<url>\n<title>\n"; WebDataRequest.flags_ kWebDataAdd or 0 (removed) → WebDataReply
    Bookmark  = 0x01,
    // → WebDataReply (count_) + memory, a line each in the order made: "<url>\t<title>\n"
    Bookmarks = 0x02,
    // A page shown: memory "<url>\n<title>\n" → WebDataReply
    Visit     = 0x03,
    // WebDataRequest (query_: words in the address or title, "" for all; limit_) → WebDataReply
    // + memory, newest first: "<url>\t<title>\t<last visit, unix seconds>\t<visits>\n"
    History   = 0x04,
    // WebDataRequest (query_: what's typed; limit_) → WebDataReply + memory, best first:
    // "<b for a bookmark, h for history>\t<url>\t<title>\n"
    Suggest   = 0x05,
    // memory "<url>\n": that page out of history; no memory: all of it → WebDataReply
    Forget    = 0x06,
    Changed   = 0xFF,   // broadcast: bookmarks or history changed
};
inline constexpr uint32_t kWebDataAdd = 1;

struct WebDataRequest { // 256 bytes
    uint32_t flags_;
    uint32_t limit_;
    char     query_[248];
};
static_assert(sizeof(WebDataRequest) == 256);

struct WebDataReply { // 256 bytes
    uint32_t ok_;        // 1: done (and, for a change, on the disk)
    uint32_t count_;     // how many lines came
    uint8_t  pad_[248];
};
static_assert(sizeof(WebDataReply) == 256);

}  // namespace fbx::shared
