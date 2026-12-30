#pragma once

// XBus services: security, sandboxing, locking, login, secrets and permissions.
// Part of shared/protocol.h (review #10), which includes every part.

#include "shared/protocol/core.h"

namespace fbx::shared {

// ─── Sandbox ──────────────────────────────────────────────────────────────────
// Service: com.freebsdx.Sandbox
//
// Apps call cap_enter() after connecting and rendering initialises, then
// immediately send EnterSandbox so the server can track capability-mode clients
// and apply tighter per-opcode policy.

enum class SandboxOpcode : uint32_t {
    EnterSandbox = 0x01,  // app → server: cap_enter() succeeded; payload: SandboxInfo
};

struct SandboxInfo {
    uint32_t api_version_{1};  // protocol version; currently always 1
    uint32_t flags_{0};        // reserved — set to 0
    uint32_t padding_[62]{};   // pad to 256 bytes
};
static_assert(sizeof(SandboxInfo) == 256);

// ─── Security Context ──────────────────────────────────────────────────────
// Sent by native xkit apps (surface_id_=0) and by the Wayland bridge
// (surface_id_ = the bridge surface being tagged) to declare app identity.
enum class SecurityContextOpcode : uint32_t {
    SetContext = 0x01,  // app/bridge → server: announce identity
    GetContext = 0x02,  // → server: query; response echoes this struct
};

struct SecurityContextInfo {  // must be ≤ 256 bytes (XBusMessage payload)
    uint32_t surface_id_;          // 0 = socket-level (native apps); else bridge surface
    char     app_id_[64];          // e.g. "com.freebsdx.Files"
    char     sandbox_engine_[32];  // e.g. "org.freebsdx.Capsicum" / "org.freedesktop.Flatpak"
    char     instance_id_[32];     // unique per-launch (stringified PID for native apps)
    uint32_t flags_;               // reserved, set to 0
    uint8_t  padding_[120];        // pad to 256 bytes
};
static_assert(sizeof(SecurityContextInfo) == 256);

// ─── Lock Screen ─────────────────────────────────────────────────────────────
// com.freebsdx.Lock — the lock screen; PAM authentication in compositor.
//
// Flow (lock):
//   1. Idle timer fires OR PowerService triggers suspend/lid-close → Lock::Lock sent
//      (or any trusted app calls LockOpcode::Lock).
//   2. LockService spawns LockScreen.xapp, sets exclusive input mode.
//   3. LockScreen.xapp sends Register opcode so compositor knows its client socket.
//   4. All input (except media keys) is routed exclusively to the lock screen.
//
// Flow (unlock):
//   1. User types password → LockScreen.xapp sends LockOpcode::Unlock (username+pw).
//   2. LockService calls pam_authenticate(); on success: clears lock state,
//      restores normal input routing, sends LockStateChanged broadcast, kills app.

enum class LockOpcode : uint32_t {
    Lock             = 0x01, // trusted-only → ack; enters exclusive lock mode
    Unlock           = 0x02, // LockAuthRequest (username+pw) → LockState; PAM auth
    GetState         = 0x03, // → LockState (any app)
    SetTimeout       = 0x04, // LockTimeoutRequest: idle-before-lock seconds (non-sandboxed)
    GetTimeout       = 0x05, // → LockTimeoutRequest (any app)
    LockStateChanged = 0x06, // broadcast: lock state changed (LockState payload)
    Register         = 0x07, // LockScreen.xapp → compositor: "I am the lock screen"
    UnlockPin        = 0x08, // LockAuthRequest, password_ = the PIN (empty: may one be tried?)
                             // → LockState, pin_ = xsessiond's answer (xserver/pin.h)
};

struct LockState {
    uint32_t locked_;        // 1 = screen is currently locked
    uint32_t timeout_secs_;  // current idle-before-lock timeout; 0 = never
    // An Unlock's answer, when it was refused: how long before the next try is taken,
    // and whether that's because there were too many (carved from the padding).
    uint32_t retry_after_s_;
    uint32_t locked_out_;
    int32_t  pin_;           // UnlockPin's answer: 1 right, 0 wrong, 2 may be tried, < 0 why not (pin.h)
    uint8_t  pad_[236];
};
static_assert(sizeof(LockState) == 256);

struct LockAuthRequest {
    char     username_[64];  // local username; empty = PAM uses current user
    char     password_[188]; // plaintext; server clears immediately after PAM call
    uint8_t  _pad[4];
};
static_assert(sizeof(LockAuthRequest) == 256);

struct LockTimeoutRequest {
    uint32_t seconds_;  // 0 = never lock automatically
    uint32_t how_long_; // HowLong, for SetTimeout (ForNow: or the user's own, if that's sooner)
    uint8_t  pad_[248];
};
static_assert(sizeof(LockTimeoutRequest) <= 256);

// ─── Login Manager ────────────────────────────────────────────────────────────
// com.freebsdx.Login — pre-session greeter (xlogin); authenticates via PAM and
// spawns the user session (xshell) on success.
//
// Flow:
//   1. Compositor starts → spawns xlogin (is_shell=true greeter).
//   2. xlogin sends Register so compositor stores its client socket.
//   3. xlogin sends ListUsers → UsersPage responses (one per user).
//   4. User selects an account + types password → Authenticate request.
//   5. LoginService calls pam_authenticate(); on success: kills xlogin,
//      spawns xshell; on failure: sends AuthResult{success_=0}.
//
enum class LoginOpcode : uint32_t {
    ListUsers    = 0x01, // greeter → compositor: request paged user list
    Authenticate = 0x02, // LoginAuthRequest (username+pw) → LoginAuthResult
    AuthResult   = 0x03, // compositor → greeter: result of Authenticate
    UsersPage    = 0x04, // compositor → greeter: one page of LoginUsersPage
    Register     = 0x05, // greeter → compositor: "I am the login greeter"; the reply's uint32_t
                         // is 1 when it's to play the start-up sound (xkit AudioPlayer::startupSound)
    FirstDone    = 0x06, // the first-start page → compositor: somebody can sign in now
    AuthenticatePin = 0x07, // LoginAuthRequest, password_ = the PIN (empty: may one be tried?) →
                            // AuthResult, pin_ = xsessiond's answer (xserver/pin.h); the sign-in
                            // screen's alone, and only where xsessiond starts the desktops
};

struct LoginUsersPage {
    uint32_t page_;           // 0-based page index
    uint32_t total_;          // total number of users
    uint32_t valid_;          // 1 if user entry below is valid
    char     username_[64];   // Unix login name
    char     display_name_[64]; // GECOS full name (falls back to username)
    uint8_t  signed_in_;      // 1: their desktop is open, behind (switching user)
    uint8_t  pad_[115];
}; // 256 bytes (4+4+4+64+64+1+115)
static_assert(sizeof(LoginUsersPage) == 256);

struct LoginAuthRequest {
    char     username_[64];  // must match a real Unix account
    char     password_[188]; // cleared by server immediately after PAM call
    uint8_t  pad_[4];
}; // 256 bytes
static_assert(sizeof(LoginAuthRequest) == 256);

struct LoginAuthResult {
    uint32_t success_;       // 1 = authenticated, 0 = failed
    char     username_[64];  // echoed back on success
    uint32_t locked_out_;    // 1 = rejected by brute-force throttle (not a bad password)
    uint32_t retry_after_s_; // seconds to wait before retrying (when locked_out_ or backing off)
    uint32_t too_many_;      // 1 = the password was right, but as many are signed in as may be
    int32_t  pin_;           // AuthenticatePin's: 1 right, 0 wrong, 100 + digits may be tried, < 0 why not
    uint8_t  pad_[172];
}; // 256 bytes — locked_out_/retry_after_s_ carved from pad (layout-compatible)
static_assert(sizeof(LoginAuthResult) == 256);

// ─── Keychain / Secret Service (com.freebsdx.Keychain) ────────────────────────
// AES-256-CBC encrypted credential storage for sandboxed apps.
// Master-password-protected; session key held only in compositor memory.
//
// Typical flow:
//   app → Unlock(password) → KeychainStatusResponse(success, item_count)
//   app → Store(service, account, secret) → KeychainItemResponse(found=1)
//   app → Retrieve(service, account)      → KeychainItemResponse(found, secret)
//   app → Delete(service, account)        → KeychainStatusResponse(success)
//   app → List(page)                      → KeychainListPage
//   [any write op] → service broadcasts Changed to all subscribers

enum class KeychainOpcode : uint32_t {
    Unlock   = 0x01,  // KeychainUnlockRequest  → KeychainStatusResponse
    Lock     = 0x02,  // (no payload)           → KeychainStatusResponse
    Store    = 0x03,  // KeychainStoreRequest   → KeychainItemResponse
    Retrieve = 0x04,  // KeychainLookupRequest  → KeychainItemResponse
    Delete   = 0x05,  // KeychainLookupRequest  → KeychainStatusResponse
    List     = 0x06,  // KeychainPageRequest    → KeychainListPage
    Changed  = 0x07,  // broadcast: item added, updated, or removed
};

// Unlock: supply master password (PBKDF2-HMAC-SHA256 key derivation).
struct KeychainUnlockRequest {    // 256 bytes
    char    master_password_[252];
    uint8_t _pad[4];
};
static_assert(sizeof(KeychainUnlockRequest) == 256);

// Response to Unlock, Lock, and Delete.
struct KeychainStatusResponse {   // 256 bytes
    uint32_t success_;     // 1 = ok, 0 = failure (wrong password, not found, locked)
    uint32_t item_count_;  // total items currently stored (valid after Unlock)
    uint8_t  _pad[248];
};
static_assert(sizeof(KeychainStatusResponse) == 256);

// Store: write or overwrite a credential (requires unlocked keychain).
struct KeychainStoreRequest {     // 256 bytes
    char service_[80];   // reverse-DNS service id, e.g. "com.freebsdx.Browser"
    char account_[80];   // username / key label, e.g. "user@example.com"
    char secret_[96];    // plaintext secret; encrypted at rest with AES-256-CBC
};
static_assert(sizeof(KeychainStoreRequest) == 256);

// Lookup: retrieve or delete by (service, account) pair.
struct KeychainLookupRequest {    // 256 bytes
    char    service_[80];
    char    account_[80];
    uint8_t _pad[96];
};
static_assert(sizeof(KeychainLookupRequest) == 256);

// Response to Retrieve — also used as ack for Store.
struct KeychainItemResponse {     // 256 bytes
    uint32_t found_;       // 1 = found & unlocked, 0 = not found / keychain locked
    char     service_[80]; // echoed from request
    char     account_[80]; // echoed from request
    char     secret_[92];  // decrypted secret (valid only when found_==1)
    uint8_t  _pad[0];      // 4+80+80+92 = 256
};
static_assert(sizeof(KeychainItemResponse) == 256);

// One entry in a list page (no secret exposed).
struct KeychainEntry {            // 160 bytes
    char service_[80];
    char account_[80];
};
static_assert(sizeof(KeychainEntry) == 160);

// Paged list response — one entry per page (use page_ = 0, 1, 2 … total_-1).
struct KeychainListPage {         // 256 bytes
    uint32_t     page_;
    uint32_t     total_;
    uint32_t     has_more_;  // 1 if more pages remain
    uint32_t     valid_;     // 1 = entry_ is populated
    KeychainEntry entry_;    // 160 bytes
    uint8_t      _pad[80];   // 16 + 160 + 80 = 256
};
static_assert(sizeof(KeychainListPage) == 256);

// Page request for List.
struct KeychainPageRequest {      // 256 bytes
    uint32_t page_;
    uint8_t  _pad[252];
};
static_assert(sizeof(KeychainPageRequest) == 256);

// ─── Security Events ─────────────────────────────────────────────────────────
// com.freebsdx.Security — surfaces auth/audit events from utx(5) and the
// PAM stack (SSH logins, sudo grants, local login successes/failures).
//
// Flow:
//   1. xshell calls ListEvents on connect (page 0) to populate the log.
//   2. ClearEvents wipes the in-memory ring buffer.
//   3. EventAdded is broadcast whenever a new auth event is recorded.

enum class SecurityOpcode : uint32_t {
    ListEvents  = 0x01, // page in payload[0..3] → SecurityEventPage
    ClearEvents = 0x02, // no payload (no response)
    EventAdded  = 0x03, // broadcast: SecurityEvent (single new entry)
};

struct SecurityEvent {
    char     type_[8];      // "SSH", "sudo", "login", "fail"
    uint64_t timestamp_;    // Unix epoch seconds  (offset 8, aligned)
    char     user_[24];     // username            (offset 16)
    char     source_[20];   // IP address or "local" (offset 40)
    uint32_t success_;      // 1 = auth succeeded, 0 = failed (offset 60)
};                          // total = 8+8+24+20+4 = 64 bytes
static_assert(sizeof(SecurityEvent) == 64);

struct SecurityEventPage {
    uint32_t      page_;
    uint32_t      total_;
    uint32_t      count_;    // 0–3 entries in this page
    uint32_t      has_more_;
    SecurityEvent entries_[3]; // 3 × 64 = 192 bytes
};
static_assert(sizeof(SecurityEventPage) <= 256);

// ─── Package Signing (com.freebsdx.PackageSigning) ──────────────────────────
// Trust store: ~/.freebsdx-pkg-trust/keys/  (one .pub / .asc file per trusted key)
// Policy file: ~/.freebsdx-pkg-trust/policy  (require_signed=0|1\nallow_unknown=0|1)
// Signature sidecar: <pkg>.xpkg.minisig  (minisign) or  <pkg>.xpkg.sig  (GPG detached)
//
// Sign:   minisign -S -s secret.key -m App.xpkg          → App.xpkg.minisig
// Verify: minisign -V -p pubkey.pub -m App.xpkg          (exit 0 = ok)
// Alt:    gpg --detach-sign App.xpkg                     → App.xpkg.sig
//         gpg --verify App.xpkg.sig App.xpkg
//
// AppManagerService checks signatures before installing .xpkg bundles.
// When require_signed=1 any package that fails verification is rejected.
// Sandboxed apps may not call ImportKey / RemoveKey / SetPolicy.

enum class PackageSigningOpcode : uint32_t {
    ImportKey      = 0x01,  // PkgKeyImportRequest  → PkgSigningStatusResponse
    RemoveKey      = 0x02,  // PkgKeyIdRequest      → PkgSigningStatusResponse
    ListKeys       = 0x03,  // PkgKeyPageRequest    → PkgKeyListPage
    SetPolicy      = 0x04,  // PkgSigningPolicy     → PkgSigningStatusResponse
    GetPolicy      = 0x05,  // (no payload)         → PkgSigningPolicy
    SigningChanged = 0x06,  // broadcast: trust store or policy changed
};

// One trusted public key entry.  64 bytes.
struct PkgKeyEntry {
    char fingerprint_[32];  // minisign key id or GPG fingerprint (hex prefix)
    char name_[28];         // label extracted from key comment
    char type_[4];          // "ms\0" = minisign, "gpg" = GPG
};
static_assert(sizeof(PkgKeyEntry) == 64);

// Paged key list response.  256 bytes.
struct PkgKeyListPage {
    uint32_t    count_;      //  4
    uint32_t    page_;       //  4
    uint32_t    has_more_;   //  4
    uint32_t    total_;      //  4
    PkgKeyEntry entries_[3]; // 192
    uint8_t     pad_[48];    //  48  → 256
};
static_assert(sizeof(PkgKeyListPage) == 256);

// Signing policy.  256 bytes.
struct PkgSigningPolicy {
    uint32_t require_signed_; // 1 = reject packages with no valid signature
    uint32_t allow_unknown_;  // 1 = silently allow packages with no sidecar (warn only)
    uint8_t  pad_[248];
};
static_assert(sizeof(PkgSigningPolicy) == 256);

// Page request for ListKeys.  256 bytes.
struct PkgKeyPageRequest {
    uint32_t page_;
    uint8_t  pad_[252];
};
static_assert(sizeof(PkgKeyPageRequest) == 256);

// Import a public key by local file path.  256 bytes.
struct PkgKeyImportRequest {
    char    path_[252];
    uint8_t pad_[4];
};
static_assert(sizeof(PkgKeyImportRequest) == 256);

// Identify a key by fingerprint for removal.  256 bytes.
struct PkgKeyIdRequest {
    char    fingerprint_[32];
    uint8_t pad_[224];
};
static_assert(sizeof(PkgKeyIdRequest) == 256);

// Generic status / result response.  256 bytes.
struct PkgSigningStatusResponse {
    uint32_t success_;       //  4 — 1 = ok, 0 = error
    char     message_[252];  // 252
};
static_assert(sizeof(PkgSigningStatusResponse) == 256);

// ─── Privacy ─────────────────────────────────────────────────────────────────
// com.freebsdx.Privacy — kernel-level camera/microphone access control.
//
// Flow:
//   1. xshell calls GetStatus on connect.
//   2. Block/Allow calls toggle devd rules or device-node permissions.
//   3. DeviceStateChanged broadcast fires when access state or current user
//      changes (e.g. an app opens or releases the camera device).
enum class PrivacyOpcode : uint32_t {
    GetStatus          = 0x01, // → PrivacyStatus
    SetCameraBlocked   = 0x02, // PrivacyDeviceRequest → ack + broadcast (non-sandboxed)
    SetMicBlocked      = 0x03, // PrivacyDeviceRequest → ack + broadcast (non-sandboxed)
    DeviceStateChanged = 0x04, // broadcast: PrivacyStatus
};

struct PrivacyStatus {
    uint32_t camera_blocked_; // 1 = camera access globally denied
    uint32_t mic_blocked_;    // 1 = mic access globally denied
    char     camera_app_[48]; // name of app currently using camera ("" if none)
    char     mic_app_[48];    // name of app currently using mic   ("" if none)
    uint8_t  pad_[152];
};
static_assert(sizeof(PrivacyStatus) == 256);

struct PrivacyDeviceRequest {
    uint32_t blocked_;  // 1 = block, 0 = allow
    uint8_t  pad_[252];
};
static_assert(sizeof(PrivacyDeviceRequest) <= 256);

// ─── Login Sessions ───────────────────────────────────────────────────────────
// com.freebsdx.Sessions — enumerate active login sessions (who(1) / utmpx(5)).
//
// Flow:
//   1. xshell calls ListSessions on connect and on SessionChanged broadcast.
//   2. KillSession sends SIGHUP to the session leader (requires CAP_KILL or
//      the caller owning the session).
//   3. SessionChanged is broadcast when a user logs in or out.

enum class SessionOpcode : uint32_t {
    ListSessions   = 0x01, // page (uint32) in payload → SessionPage
    KillSession    = 0x02, // SessionKillRequest → ack
    SessionChanged = 0x03, // broadcast: no payload (re-poll ListSessions)
};

struct SessionEntry {                // 64 B — uint64_t first to avoid padding
    uint64_t login_time_;            // Unix epoch (seconds)
    uint32_t session_id_;            // opaque compositor-assigned id
    char     type_[8];               // "graphical" / "ssh" / "tty"
    char     user_[20];              // login username
    char     source_[24];            // IP address or tty name
};                                   // 8+4+8+20+24 = 64
static_assert(sizeof(SessionEntry) == 64);

struct SessionPage {
    uint32_t      page_;
    uint32_t      total_;
    uint32_t      count_;     // 0–3
    uint32_t      has_more_;
    SessionEntry  entries_[3]; // 3 × 64 = 192 bytes
};
static_assert(sizeof(SessionPage) <= 256);

struct SessionKillRequest {
    uint32_t session_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(SessionKillRequest) <= 256);

// ── SSH Keys ──────────────────────────────────────────────────────────────────
// com.freebsdx.SshKeys — manage ~/.ssh/authorized_keys entries.
// Reads the file line-by-line; each non-comment non-empty line is one entry.
// known_hosts_count_ in the page header is informational (~/.ssh/known_hosts).
//
// Flow:
//   1. xshell calls ListKeys on connect and on KeysChanged broadcast.
//   2. RemoveKey rewrites authorized_keys with the matching line removed.
//   3. KeysChanged is broadcast after any removal.

enum class SshKeyOpcode : uint32_t {
    ListKeys    = 0x01, // page (uint32) in payload → SshKeyPage
    RemoveKey   = 0x02, // SshKeyRemoveRequest → ack + broadcast
    KeysChanged = 0x03, // broadcast: no payload (re-poll ListKeys)
};

struct SshKeyEntry {        // 64 B — no uint64_t
    char     comment_[40];  // key comment field (null-terminated); "" if absent
    char     algo_[12];     // "ssh-ed25519", "ssh-rsa", "ecdsa-sha2-nistp256", …
    uint32_t key_id_;       // opaque compositor-assigned id for RemoveKey
    uint8_t  pad_[8];       // 40+12+4+8 = 64
};
static_assert(sizeof(SshKeyEntry) == 64);

struct SshKeyPage {
    uint32_t    page_;
    uint32_t    total_;             // total authorized_keys entries
    uint32_t    count_;             // 0–3 entries this page
    uint32_t    has_more_;
    uint32_t    known_hosts_count_; // ~/.ssh/known_hosts entry count (read-only)
    uint32_t    reserved_;          // future use; always 0
    SshKeyEntry entries_[3];        // 24 + 3×64 = 216 ≤ 256
};
static_assert(sizeof(SshKeyPage) <= 256);

struct SshKeyRemoveRequest {
    uint32_t key_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(SshKeyRemoveRequest) <= 256);

// ── App Sandbox ────────────────────────────────────────────────────────────
// com.freebsdx.AppSandbox — per-app capability permission overrides.

enum class AppSandboxOpcode : uint32_t {
    ListApps      = 0x01, // uint32_t page → AppSandboxPage
    SetPermission = 0x02, // AppSandboxPermRequest → ack
    PermsChanged  = 0x03, // broadcast (no payload — shell re-fetches)
    // broadcast: AppSandboxConsentRequest — a sandboxed app asked for a
    // capability the user has never decided on; its request is held until the
    // shell's answer arrives as SetPermission (allow or deny), then replayed.
    ConsentRequested = 0x04,
};

struct AppSandboxConsentRequest {
    char     identifier_[64];
    char     display_name_[48];
    uint32_t permission_;  // 0=network, 1=cam, 2=mic, 5=screencapture; or a question for once (kConsentLocalAi)
    char     detail_[140]; // network: the hosts it asks for, "\n" between (kConsentLocalAi: what's fetched); 64+48+4+140 = 256
};
static_assert(sizeof(AppSandboxConsentRequest) == 256);

struct AppSandboxPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    char     identifier_[64];
    char     display_name_[48];
    uint32_t net_allowed_;
    uint32_t cam_allowed_;
    uint32_t mic_allowed_;
    uint32_t fs_allowed_;
    uint32_t gpu_allowed_;
    uint32_t screencap_allowed_;  // carved from pad (layout-compatible); 0 default-deny
    uint32_t decided_;            // bit n: the user said yes or no to permission n
    uint8_t  pad_[100];
};
static_assert(sizeof(AppSandboxPage) == 256);

struct AppSandboxPermRequest {
    char     identifier_[64];
    uint32_t permission_;  // 0=net,1=cam,2=mic,3=fs,4=gpu,5=screencapture
    uint32_t allowed_;     // 1=grant, 0=revoke
    uint8_t  pad_[184];    // 64+4+4+184 = 256
};
static_assert(sizeof(AppSandboxPermRequest) == 256);

// ── Screen Lock ────────────────────────────────────────────────────────────
// com.freebsdx.ScreenLock — auto-lock policy and manual lock trigger.

enum class ScreenLockOpcode : uint32_t {
    GetPolicy     = 0x01, // → ScreenLockPolicy
    SetPolicy     = 0x02, // ScreenLockPolicy → ack
    LockNow       = 0x03, // no payload → ack (locks immediately)
    PolicyChanged = 0x04, // broadcast: ScreenLockPolicy
};

struct ScreenLockPolicy {
    uint32_t enabled_;          // 1 = auto-lock active
    uint32_t timeout_seconds_;  // 0=never, otherwise idle timeout
    uint32_t require_password_; // 1 = ask password on wake
    uint32_t lock_on_sleep_;    // 1 = lock when lid closes / system sleeps
    uint32_t background_;       // the lock screen's: 0 = leave as it is, 1 = wallpaper, 2 = matrix rain
    uint8_t  pad_[236];         // 20+236 = 256
};
static_assert(sizeof(ScreenLockPolicy) == 256);

// ── TOTP Authenticator ────────────────────────────────────────────────────
// com.freebsdx.Totp — list OTP accounts and fetch current codes.

enum class TotpOpcode : uint32_t {
    ListAccounts = 0x01, // uint32_t page → TotpAccountPage
    GetCode      = 0x02, // TotpCodeRequest → TotpCodeResponse
    AccountAdded = 0x03, // broadcast (no payload — shell re-fetches)
};

struct TotpAccountPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    char     id_[32];      // stable opaque id
    char     issuer_[48];  // e.g. "GitHub"
    char     account_[64]; // e.g. "user@example.com"
    uint8_t  pad_[96];     // 16+32+48+64+96 = 256
};
static_assert(sizeof(TotpAccountPage) == 256);

struct TotpCodeRequest {
    char     id_[32];    // matches TotpAccountPage::id_
    uint8_t  pad_[224];  // 32+224 = 256
};
static_assert(sizeof(TotpCodeRequest) == 256);

struct TotpCodeResponse {
    char     code_[8];         // "123456\0\0"
    uint32_t seconds_remaining_; // seconds until code rolls over
    uint8_t  pad_[244];        // 8+4+244 = 256
};
static_assert(sizeof(TotpCodeResponse) == 256);

// ── Security Keys ───────────────────────────────────────────────────────────
// com.freebsdx.SecurityKey — registered FIDO2/U2F hardware security keys.
//
// Flow:
//   1. Shell calls ListKeys(page) → paged SecurityKeyPage.
//   2. User taps "Register" → RegisterKey → ack (device prompts for touch
//      out-of-band, outside this protocol).
//   3. User taps Remove → RemoveKey(SecurityKeyRequest) → ack + broadcast.
//   4. Compositor broadcasts KeysChanged on register/remove elsewhere
//      (no payload — shell re-fetches).

enum class SecurityKeyOpcode : uint32_t {
    ListKeys    = 0x01, // uint32_t page → SecurityKeyPage
    RegisterKey = 0x02, // no payload → ack (key added out-of-band)
    RemoveKey   = 0x03, // SecurityKeyRequest{key_id_} → ack + broadcast
    KeysChanged = 0x04, // broadcast (no payload — shell re-fetches)
};

struct SecurityKeyPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    uint32_t key_id_;
    uint32_t added_ts_;    // unix timestamp when registered
    char     label_[64];   // user-assigned name, e.g. "YubiKey 5C"
    uint8_t  pad_[168];    // 24+64+168 = 256
};
static_assert(sizeof(SecurityKeyPage) == 256);

struct SecurityKeyRequest {
    uint32_t key_id_;
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(SecurityKeyRequest) == 256);

// ── com.freebsdx.Accounts (#37): Settings' Accounts page ──
// The caller's own account, and the people who can sign in. What changes goes
// through the root broker's account.* actions; each change answers AccountResult
// and, if it was done, a Changed broadcast follows (no payload: ask again).
enum class AccountsOpcode : uint32_t {
    Me           = 0x01, // → AccountPerson (the caller)
    People       = 0x02, // page (uint32) → AccountPage
    SetPicture   = 0x03, // AccountPictureRequest → AccountResult
    SetName      = 0x04, // AccountNameRequest → AccountResult
    SetPassword  = 0x05, // AccountPasswordRequest → AccountResult
    AddPerson    = 0x06, // AccountAddRequest → AccountResult
    RemovePerson = 0x07, // AccountRemoveRequest → AccountResult
    Changed      = 0x08, // broadcast
    DiskPassword = 0x09, // AccountPasswordRequest → AccountResult: an encrypted disk's; both empty: is it encrypted (-ENOENT: no)?
    ResetSettings = 0x0A, // AccountResetRequest → AccountResetState; done as the desktop starts again, right away
    SharingPassword = 0x0B, // AccountPasswordRequest → AccountResult: the caller's password for folders shared with
                            // other computers; current_ = their sign-in password, next_ = the new one (empty: none any
                            // more); both empty: is there one (-ENOENT: no)?
    Pin          = 0x0C, // AccountPasswordRequest → AccountResult: the caller's PIN for this computer (pin.h);
                         // current_ = their password, next_ = the PIN (empty: none any more); both empty: is
                         // there one (-ENOENT: no)? -EACCES: the password wasn't right.
};

struct AccountPerson {      // 120 B
    char     login_[17];
    char     full_name_[65];
    uint8_t  admin_;        // in wheel
    uint8_t  has_picture_;  // one is kept for the sign-in screen
    uint8_t  me_;
    uint8_t  pad_[35];
};
static_assert(sizeof(AccountPerson) == 120);

struct AccountPage {
    uint32_t      page_, total_, count_, has_more_;
    AccountPerson entries_[2];   // 16 + 240 = 256
};
static_assert(sizeof(AccountPage) == 256);

// A picture file of the caller's (PNG or JPEG, at most 2 MiB); empty: none again.
struct AccountPictureRequest { char path_[256]; };
struct AccountNameRequest    { char full_name_[65]; uint8_t pad_[191]; };
struct AccountPasswordRequest { char current_[128]; char next_[128]; };   // scrubbed once used
struct AccountAddRequest {
    char    login_[17];
    uint8_t admin_;
    char    full_name_[65];
    char    password_[128];
    uint8_t pad_[45];
};
struct AccountRemoveRequest  { char login_[17]; uint8_t delete_files_; uint8_t pad_[238]; };
static_assert(sizeof(AccountPictureRequest) == 256 && sizeof(AccountNameRequest) == 256 &&
              sizeof(AccountPasswordRequest) == 256 && sizeof(AccountAddRequest) == 256 &&
              sizeof(AccountRemoveRequest) == 256);

// 0: done. Otherwise why not, as the root broker said it (a negative errno):
// -EACCES the current password isn't right; -EPERM not an administrator (or not theirs);
// -EEXIST that name is taken; -EBUSY not oneself; -EINVAL not something it takes;
// -EFTYPE not a picture; -ENOENT no such one; -ENOTCONN the broker isn't there.
// The caller's settings as at first, or the ones from before that put back.
struct AccountResetRequest {
    char    password_[128];
    uint8_t what_;          // 0: only asks what there is (no password), 1: reset, 2: put back
    uint8_t pad_[127];
};
struct AccountResetState {
    int32_t  result_;       // -EACCES: not the password
    uint32_t pad_;
    int64_t  last_;         // when the old settings that are kept were set aside; 0: none are
    int64_t  kept_seconds_; // for so long
    uint8_t  pad2_[232];
};
static_assert(sizeof(AccountResetRequest) == 256 && sizeof(AccountResetState) == 256);

struct AccountResult { int32_t result_; uint8_t pad_[252]; };
static_assert(sizeof(AccountResult) == 256);

// ── com.freebsdx.Sharing: folders of this computer shared with other computers (SMB) ──
// Files ("Share this folder") and Settings (Sharing) only. One person's folders at a time, from
// their own home; xsessiond keeps the list (share_listener.h) and the port open while it has one.
enum class SharingOpcode : uint32_t {
    List  = 0x01, // index (uint32) → SharingEntry: the index-th shared folder
    Share = 0x02, // SharingFolder → SharingResult: shared (a folder shared already: its name and mode changed)
    Stop  = 0x03, // SharingFolder (name_) → SharingResult: no longer shared
    // SharingPeople (name_) → SharingPeople: who beside the caller may open that folder (count_
    // 0: everyone with a sharing password, or the caller alone, as its mine_ says).
    People    = 0x04,
    // SharingPeople → SharingResult: these may open it beside the caller (it becomes mine_ if
    // it wasn't; count_ 0 leaves it the caller's alone). -EINVAL: not a login of this computer.
    SetPeople = 0x05,
};

inline constexpr size_t kSharingMostPeople = 11;   // on one folder, beside its owner
struct SharingPeople {
    int32_t result_;        // (a reply's) 0, or -ENOENT: no such folder of the caller's
    uint8_t count_;
    uint8_t guest_;         // (a reply's) a guest may open it too
    uint8_t pad_[2];
    char    name_[48];      // the folder, as other computers see it
    char    logins_[kSharingMostPeople][17];
    uint8_t pad2_[13];
};
static_assert(sizeof(SharingPeople) == 256);

struct SharingEntry {
    int32_t  result_;       // 0; -ENOENT: no such index (total_ still said)
    uint8_t  total_;        // how many folders are shared (at most 64)
    uint8_t  mine_;         // 1: for its owner alone; 0: for everyone with a sharing password
    uint8_t  writable_;     // others may change what's in it
    uint8_t  others_;       // 1: someone else on this computer shares their folders (none of these are the caller's)
    char     name_[48];     // as other computers see it
    char     path_[200];
};
static_assert(sizeof(SharingEntry) == 256);

struct SharingFolder {
    uint8_t writable_;
    uint8_t mine_;          // for the caller alone (else everyone with a sharing password)
    uint8_t guest_;         // 0: as it was; 1: no guests; 2: a guest may open it too (read-only and
                            // for everyone only: else no guests)
    uint8_t pad_[5];
    char    name_[48];
    char    path_[200];     // a folder in the caller's home
};
static_assert(sizeof(SharingFolder) == 256);

// -EBUSY: someone else's folders are shared; -EEXIST: that name is taken; -EINVAL: not a
// folder that can be shared (outside the home, the home itself, hidden, not there).
struct SharingResult { int32_t result_; uint8_t pad_[252]; };
static_assert(sizeof(SharingResult) == 256);

}  // namespace fbx::shared
