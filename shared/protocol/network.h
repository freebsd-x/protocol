#pragma once

// XBus services: networking, Wi-Fi, Bluetooth, remote access and transfers.
// Part of shared/protocol.h (review #10), which includes every part.

#include "shared/protocol/core.h"

namespace fbx::shared {

enum class NetworkOpcode : uint32_t {
    GetStatus      = 0x01,  // → NetworkStatus (any app)
    Scan           = 0x02,  // WifiScanRequest → WifiScanPage (any app)
    Connect        = 0x03,  // WifiConnectRequest (non-sandboxed)
    Disconnect     = 0x04,  // fire-and-forget (non-sandboxed): leaves the network, Wi-Fi stays on
    NetworkChanged = 0x05,  // broadcast: connection state changed
    Reconnect      = 0x06,  // fire-and-forget: Wi-Fi on again, back to the saved network
    TurnOff        = 0x07,  // fire-and-forget (non-sandboxed): Wi-Fi off, the adapter too
};

struct WifiNetwork {
    char     ssid_[32];
    char     bssid_[20];       // "XX:XX:XX:XX:XX:XX\0"
    int32_t  signal_strength_; // dBm (typically -100 to 0)
    uint32_t is_secure_;       // 1 = requires passphrase
    uint32_t security_type_;   // 0=open, 1=WPA2, 2=WPA3
    uint8_t  pad_[168];        // pad to 228 bytes — allows 1 per payload page
};
static_assert(sizeof(WifiNetwork) <= 256);

// Paged scan result: 1 network per page (WifiNetwork fills most of payload).
struct WifiScanPage {
    uint32_t    page_;     // 0-based
    uint32_t    total_;    // total networks found
    uint32_t    has_more_; // 1 if more pages exist
    uint32_t    valid_;    // 1 if network_ is populated
    WifiNetwork network_;
};
static_assert(sizeof(WifiScanPage) <= 256);

struct WifiScanRequest {
    uint32_t page_;    // which page to fetch
    // Non-zero: page 0 is the last scan's results, without starting a new scan.
    // (A list that refreshes on NetworkChanged sets it: a scan ends with
    // NetworkChanged, so asking for a new one there never stops.)
    uint8_t  cached_only_;
    uint8_t  pad_[251];
};
static_assert(sizeof(WifiScanRequest) <= 256);

struct WifiConnectRequest {
    char    ssid_[64];        // target SSID
    char    passphrase_[128]; // WPA passphrase (empty string for open networks)
    uint8_t pad_[64];
};
static_assert(sizeof(WifiConnectRequest) <= 256);

struct NetworkStatus {
    uint32_t is_connected_;
    char     current_ssid_[32];
    char     ip_address_[16];
    int32_t  signal_strength_;  // dBm of current connection; 0 if disconnected
    uint64_t rx_bytes_;         // cumulative bytes received on the active interface
    uint64_t tx_bytes_;         // cumulative bytes sent
    uint32_t wifi_;             // 1 = the computer has Wi-Fi
    uint8_t  pad_[180];
};
static_assert(sizeof(NetworkStatus) <= 256);

// ─── Bluetooth ────────────────────────────────────────────────────────────
// com.freebsdx.Bluetooth — hccontrol / bthidd / hcsecd integration.
enum class BluetoothOpcode : uint32_t {
    GetState      = 0x01,  // → BluetoothState (adapter present/enabled)
    SetEnabled    = 0x02,  // BluetoothEnableRequest (non-sandboxed)
    Scan          = 0x03,  // fire-and-forget: begin 10s inquiry; results broadcast as DeviceFound
    StopScan      = 0x04,  // stop ongoing inquiry
    ListDevices   = 0x05,  // → paged BluetoothDevicePage (paired/known devices)
    Connect       = 0x06,  // BluetoothDeviceRequest (non-sandboxed)
    Disconnect    = 0x07,  // BluetoothDeviceRequest (non-sandboxed)
    Pair          = 0x08,  // BluetoothDeviceRequest (non-sandboxed)
    Forget        = 0x09,  // BluetoothDeviceRequest (non-sandboxed)
    DeviceFound   = 0x0A,  // broadcast: BluetoothDevice discovered during scan
    DeviceChanged = 0x0B,  // broadcast: connection/pair state changed
    StateChanged  = 0x0C,  // broadcast: BluetoothState (adapter power, a scan begun or over)
    PairingDone   = 0x0D,  // broadcast: BluetoothPairingDone (a Pair or Connect is over)
    PairingCode   = 0x0E,  // broadcast: BluetoothPairingCode (to be typed on the keyboard being paired)
};

// Compact 6-byte BD_ADDR stored as 6 chars (MSB first, e.g. "00:11:22:33:44:55")
struct BluetoothAddr {
    char str_[18]; // "XX:XX:XX:XX:XX:XX\0"
};

struct BluetoothDevice {
    BluetoothAddr addr_;     // BD_ADDR string
    char          name_[64]; // human-readable name (NUL-terminated)
    uint32_t      paired_;   // 1 = in hcsecd.conf / known
    uint32_t      connected_; // 1 = active ACL link
    uint32_t      rssi_;     // signal strength 0–100 (0 if unknown)
    uint8_t       pad_[142]; // pad to 256 bytes
};
static_assert(sizeof(BluetoothDevice) <= 256);

struct BluetoothDevicePage {
    uint32_t       page_;         // 0-based page index
    uint32_t       total_;        // total known devices
    uint32_t       count_;        // devices in this page (0–3)
    uint32_t       has_more_;
    BluetoothDevice devices_[1];  // 1 device per page (256 bytes per device)
};
static_assert(sizeof(BluetoothDevicePage) <= 256);

struct BluetoothState {
    uint32_t present_;   // 1 = adapter detected (hci0 exists)
    uint32_t enabled_;   // 1 = adapter up
    uint32_t scanning_;  // 1 = inquiry in progress
    uint8_t  pad_[244];
};
static_assert(sizeof(BluetoothState) <= 256);

struct BluetoothEnableRequest {
    uint32_t enabled_; // 1 = up, 0 = down
    uint8_t  pad_[252];
};
static_assert(sizeof(BluetoothEnableRequest) <= 256);

struct BluetoothDeviceRequest {
    BluetoothAddr addr_;    // target device
    uint8_t       pad_[238];
};
static_assert(sizeof(BluetoothDeviceRequest) <= 256);

// How a Pair or Connect ended: 0 done, else a negative errno (-EHOSTDOWN: not in
// reach; -ETIMEDOUT, -ECONNREFUSED, -EACCES: it wouldn't pair).
struct BluetoothPairingDone {
    BluetoothAddr addr_;
    int32_t       result_;
    uint8_t       pad_[232];
};
static_assert(sizeof(BluetoothPairingDone) <= 256);

// Typed on the keyboard that's being paired, then Enter: it proves that it's the one connected to.
struct BluetoothPairingCode {
    BluetoothAddr addr_;
    char          code_[10];     // digits
    uint8_t       pad_[228];
};
static_assert(sizeof(BluetoothPairingCode) <= 256);

// ─── VPN (WireGuard) ──────────────────────────────────────────────────────
// com.freebsdx.VPN — wg(4) kernel module; wg-quick bring-up/tear-down.
enum class VpnOpcode : uint32_t {
    GetStatus    = 0x01,  // → VpnStatus (any app)
    Connect      = 0x02,  // VpnConnectRequest (non-sandboxed)
    Disconnect   = 0x03,  // VpnConnectRequest.interface_ names the tunnel (non-sandboxed)
    ImportConfig = 0x04,  // VpnImportRequest: copy .conf → /etc/wireguard/ (non-sandboxed)
    VpnChanged   = 0x05,  // broadcast: tunnel up/down state changed
};

struct VpnStatus {
    uint32_t connected_;       // 1 = tunnel is up
    char     interface_[16];   // active wg interface, e.g. "wg0" (empty if none)
    char     endpoint_[64];    // server address:port from wg show
    char     ip_address_[20];  // assigned tunnel IP from ifconfig
    uint64_t rx_bytes_;        // bytes received (from wg show transfer)
    uint64_t tx_bytes_;        // bytes sent
    uint8_t  pad_[136];
};
static_assert(sizeof(VpnStatus) <= 256);

struct VpnConnectRequest {
    char    interface_[16]; // wg interface, e.g. "wg0"; empty = first available .conf
    uint8_t pad_[240];
};
static_assert(sizeof(VpnConnectRequest) <= 256);

struct VpnImportRequest {
    char    path_[252]; // absolute path to .conf file
    uint8_t _pad[4];
};
static_assert(sizeof(VpnImportRequest) == 256);

struct VpnImportResult {    // (begins as VpnStatus does)
    uint32_t failed_;        // 0xFFFFFFFF if it wasn't added
    char     interface_[16]; // the name it got
    char     message_[236];  // why not
};
static_assert(sizeof(VpnImportResult) == 256);

// ─── Mobile network (a modem) ─────────────────────────────────────────────────
// com.freebsdx.Modem — a USB modem dongle, a phone sharing its connection over USB, or a
// built-in modem (xserver/modem_info.h has the three kinds). Reading is open to every app;
// the rest is Settings' and the shell's. The SIM's PIN and the APN's password are passed on
// to xsessiond and kept nowhere.
enum class ModemOpcode : uint32_t {
    GetStatus    = 0x01,  // → ModemStatus
    EnterPin     = 0x02,  // ModemPinRequest → ModemStatus (result_: 0, or -errno)
    Connect      = 0x03,  // ModemConnectRequest → ModemStatus
    Disconnect   = 0x04,  // ModemConnectRequest.interface_ → ModemStatus
    ModemChanged = 0x05,  // broadcast: ModemStatus, as a modem comes, goes or changes
};

struct ModemStatus {
    uint8_t  present_;          // 1: there is a modem (the rest describes it)
    uint8_t  kind_;             // modem::Kind: 0 network card, 1 MBIM, 2 AT on a serial port
    uint8_t  sim_;              // modem::Sim: 0 unknown, 1 ready, 2 PIN, 3 PUK, 4 none, 5 failed
    uint8_t  reg_;              // modem::Reg: 0 unknown, 1 off, 2 searching, 3 home, 4 roaming, 5 denied
    uint8_t  tech_;             // modem::Tech: 0 unknown, 2 2G, 3 3G, 4 LTE
    int8_t   bars_;             // 0 to 4; -1 unknown
    int8_t   pin_tries_;        // left before the PUK; -1 not said
    uint8_t  connected_;        // 1: online through it
    uint8_t  roaming_allowed_;
    uint8_t  can_connect_;      // 0: shown only (an AT modem: FreeBSD 15 has no PPP)
    uint8_t  pad0_[2];
    int32_t  dbm_;              // the signal, or -999
    int32_t  result_;           // of the request this answers: 0, or -errno
    char     interface_[16];    // "umb0", "ue0", or the serial port's "cuaU0.1"
    char     provider_[64];     // the network's name, as the modem gives it
    char     address_[20];      // its IPv4 address, while connected
    char     model_[64];        // what it is ("Huawei E3372", the firmware's name, ...)
    // Data sent and received through it, in bytes, cut to whole megabytes (10^6: told once a
    // megabyte, not at every look): since it connected, and this month (kept in modem.used).
    uint64_t used_now_;
    uint64_t used_month_;
    uint8_t  pad_[56];
};
static_assert(sizeof(ModemStatus) == 256);
static_assert(offsetof(ModemStatus, used_now_) == 184 && offsetof(ModemStatus, used_month_) == 192);

struct ModemPinRequest {
    char    interface_[16];
    char    pin_[16];           // 4 to 8 digits
    char    puk_[16];           // 8 digits, when the SIM asks for its PUK (then pin_ is the new PIN)
    uint8_t pad_[208];
};
static_assert(sizeof(ModemPinRequest) == 256);

struct ModemConnectRequest {
    char    interface_[16];
    char    apn_[64];           // the provider's access point ("internet", "lte.ktfwing.com")
    char    username_[48];      // most providers: none
    char    password_[48];
    uint8_t roaming_;           // 1: allowed abroad
    uint8_t pad_[79];
};
static_assert(sizeof(ModemConnectRequest) == 256);

// ─── Remote Desktop (VNC/RFB) ─────────────────────────────────────────────────
// com.freebsdx.RemoteDesktop — built-in RFB 3.8 server on TCP port 5900.
// Screen captured via ScreenshotService; input injected back into compositor.
//
enum class RemoteDesktopOpcode : uint32_t {
    GetStatus     = 0x01, // → RemoteDesktopStatus
    Enable        = 0x02, // start RFB server
    Disable       = 0x03, // stop RFB server, disconnect all clients
    SetPassword   = 0x04, // RemoteDesktopPasswordRequest → ack
    StatusChanged = 0x05, // broadcast: server started/stopped or client connected/disconnected
    SetEncrypted  = 0x06, // uint32: 1 = only the encrypted sign-in is taken → RemoteDesktopStatus
};

struct RemoteDesktopStatus {
    uint32_t running_;       // 1 = RFB server is listening
    uint32_t port_;          // TCP port (default 5900)
    uint32_t client_count_;  // number of currently connected VNC clients
    uint32_t password_set_;  // 1 = password protection enabled
    uint32_t encrypted_only_; // 1 = a viewer that doesn't encrypt the connection is refused
    char     fingerprint_[100]; // the certificate's SHA-256 (AB:CD:...), empty until there is one
    uint8_t  pad_[136];
};
static_assert(sizeof(RemoteDesktopStatus) <= 256);

struct RemoteDesktopPasswordRequest {
    char    password_[128]; // empty string = disable password
    uint8_t pad_[128];
};
static_assert(sizeof(RemoteDesktopPasswordRequest) <= 256);

// ─── Downloads (com.freebsdx.Downloads) ──────────────────────────────────────
// Tracks file downloads initiated by any sandboxed app that requested the
// Downloads capability.  Exposes paged listing, open-folder, and clear.
//
// Flow:
//   1. xshell calls ListDownloads(page=0) on connect.
//   2. DownloadProgress is broadcast every ~1 s while transfers are active.
//   3. DownloadCompleted / DownloadFailed are broadcast on terminal state.

enum class DownloadOpcode : uint32_t {
    ListDownloads    = 0x01, // page in payload[0..3] → DownloadPage
    OpenFile         = 0x02, // payload: DownloadFileRequest  (no response)
    ClearCompleted   = 0x03, // no payload (no response)
    DownloadProgress = 0x04, // broadcast: DownloadEntry (updated entry)
    DownloadComplete = 0x05, // broadcast: DownloadEntry (state_ = 1)
    DownloadFailed   = 0x06, // broadcast: DownloadEntry (state_ = 2)
};

struct DownloadEntry {
    uint64_t total_bytes_;     // 0 if unknown              (offset  0)
    uint64_t received_bytes_;  // bytes received so far     (offset  8)
    uint32_t id_;              // opaque handle for OpenFile (offset 16)
    uint32_t speed_kbps_;      // current transfer rate     (offset 20)
    uint32_t state_;           // 0=active 1=done 2=failed  (offset 24)
    uint8_t  pad_[4];          //                           (offset 28)
    char     filename_[64];    // display name (UTF-8)      (offset 32)
};                             // total = 32 + 64 = 96 bytes
static_assert(sizeof(DownloadEntry) == 96);

struct DownloadPage {
    uint32_t      page_;
    uint32_t      total_;
    uint32_t      count_;     // 0–2 entries in this page
    uint32_t      has_more_;
    DownloadEntry entries_[2]; // 2 × 96 = 192 bytes
};
static_assert(sizeof(DownloadPage) <= 256);

struct DownloadFileRequest {
    uint32_t id_;      // download id to open
    uint8_t  pad_[252];
};
static_assert(sizeof(DownloadFileRequest) <= 256);

// ─── Firewall ────────────────────────────────────────────────────────────────
// com.freebsdx.Firewall — pf(4) / ipfw(8) control.
//
// Flow:
//   1. xshell calls GetStatus on connect; FirewallService reads pf/ipfw state.
//   2. SetEnabled up/downs the firewall; BlockAllInbound inserts a catch-all
//      block rule before existing rules (emergency lock-down).
//   3. StatusChanged broadcast fires after any state change.
enum class FirewallOpcode : uint32_t {
    GetStatus       = 0x01, // → FirewallStatus
    SetEnabled      = 0x02, // FirewallEnableRequest → ack + broadcast (non-sandboxed)
    BlockAllInbound = 0x03, // (no payload) → ack (non-sandboxed)
    StatusChanged   = 0x04, // broadcast: FirewallStatus
};

struct FirewallStatus {
    uint32_t enabled_;      // 1 = firewall active
    uint32_t rule_count_;   // active rule count
    uint32_t block_all_;    // 1 = emergency block-all-inbound rule in effect
    uint32_t unknown_;     // 1 = FreeBSD tells only root: enabled_ is what was set since the computer started
    uint8_t  pad_[240];
};
static_assert(sizeof(FirewallStatus) <= 256);

struct FirewallEnableRequest {
    uint32_t enabled_;      // 1 = enable, 0 = disable
    uint8_t  pad_[252];
};
static_assert(sizeof(FirewallEnableRequest) <= 256);

// ─── DNS Ad-Blocker (com.freebsdx.AdBlock) ───────────────────────────────────
// System-level DNS sinkhole via unbound(8) + regularly-updated blocklist.
// Counts reflect the number of domains currently in the active blocklist.
//
// Flow:
//   1. xshell calls GetStatus on connect.
//   2. SetEnabled(1/0) starts/stops the unbound instance.
//   3. UpdateList triggers an async blocklist refresh; StatusChanged is
//      broadcast when the new list is applied.

enum class AdBlockOpcode : uint32_t {
    GetStatus    = 0x01, // → AdBlockStatus
    SetEnabled   = 0x02, // payload: AdBlockEnableRequest (no response)
    UpdateList   = 0x03, // no payload; async — StatusChanged broadcast on completion
    StatusChanged = 0x04, // broadcast: AdBlockStatus
};

struct AdBlockStatus {
    uint32_t enabled_;          // 1 = sinkhole active
    uint32_t domain_count_;     // number of blocked domains
    char     list_updated_[24]; // human-readable date "Jan 14 2026\0"
    uint32_t updating_;         // 1 = list refresh in progress
    uint8_t  pad_[220];
};
static_assert(sizeof(AdBlockStatus) == 256);

struct AdBlockEnableRequest {
    uint32_t enabled_; // 1 = on, 0 = off
    uint8_t  pad_[252];
};
static_assert(sizeof(AdBlockEnableRequest) <= 256);

// ─── Airplane Mode ────────────────────────────────────────────────────────────
// com.freebsdx.AirplaneMode — master wireless kill-switch (Wi-Fi + Bluetooth).
//
// Flow:
//   1. xshell calls GetState on connect.
//   2. SetEnabled=1: compositor snapshots current Wi-Fi+BT state into
//      wifi_was_on_ / bt_was_on_, then disables both radios.
//   3. SetEnabled=0: compositor restores wifi_was_on_ / bt_was_on_.
//   4. StateChanged broadcast fires after any toggle.

enum class AirplaneModeOpcode : uint32_t {
    GetState   = 0x01, // → AirplaneModeState
    SetEnabled = 0x02, // AirplaneModeEnableRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: AirplaneModeState
};

struct AirplaneModeState {
    uint32_t enabled_;      // 1 = airplane mode on (all radios off)
    uint32_t wifi_was_on_;  // pre-flight Wi-Fi state (restored on disable)
    uint32_t bt_was_on_;    // pre-flight Bluetooth state (restored on disable)
    uint8_t  pad_[244];     // 4+4+4+244 = 256
};
static_assert(sizeof(AirplaneModeState) == 256);

struct AirplaneModeEnableRequest {
    uint32_t enabled_;
    uint8_t  pad_[252];
};
static_assert(sizeof(AirplaneModeEnableRequest) <= 256);

// ── Open Network Connections ──────────────────────────────────────────────────
// com.freebsdx.NetConns — live snapshot of active TCP/UDP sockets, equivalent
// to netstat -an.  Client polls every 5 seconds; no broadcast.
//
// Flow:
//   1. xshell calls ListConns (with page number) on connect and every 5 s.
//   2. Compositor reads /proc/net/tcp+udp (Linux) or sockstat(1) output
//      (FreeBSD) and returns pages newest-first.

enum class NetConnOpcode : uint32_t {
    ListConns = 0x01, // page (uint32) in payload → ConnPage
};

struct ConnEntry {          // 64 B — no uint64_t
    char     proto_[4];     // "TCP" or "UDP"
    char     local_[24];    // "addr:port" (null-terminated)
    char     remote_[24];   // "addr:port" or "-" for LISTEN
    char     state_[8];     // "ESTABL", "LISTEN", "TIMEWT", "CLOSWT", etc.
    uint32_t pid_;          // owning process PID (0 = unknown)
};                          // 4+24+24+8+4 = 64
static_assert(sizeof(ConnEntry) == 64);

struct ConnPage {
    uint32_t  page_;
    uint32_t  total_;
    uint32_t  count_;       // 0–3
    uint32_t  has_more_;
    ConnEntry entries_[3];  // 3 × 64 = 192
};                          // 16 + 192 = 208 ≤ 256
static_assert(sizeof(ConnPage) <= 256);

// ── DNS Configuration ──────────────────────────────────────────────────────
// Flow:
//   1. Shell calls GetConfig on connect → DnsConfig.
//   2. User picks Auto/DoH/Custom → SetMode → compositor writes /etc/resolv.conf.
//   3. ConfigChanged broadcast carries updated DnsConfig.

enum class DnsOpcode : uint32_t {
    GetConfig     = 0x01, // → DnsConfig
    SetMode       = 0x02, // DnsSetRequest →
    ConfigChanged = 0x03, // broadcast → DnsConfig
};

struct DnsConfig {
    uint32_t mode_;          // 0=Auto (DHCP), 1=DoH (Cloudflare), 2=Custom
    char     resolver_[48];  // active resolver label shown in QS sub-label
    char     doh_url_[48];   // DoH endpoint, e.g. "https://1.1.1.1/dns-query"
    char     custom_ip_[20]; // user-specified custom resolver IP
    uint8_t  pad_[136];      // 4+48+48+20+136 = 256
};
static_assert(sizeof(DnsConfig) == 256);

struct DnsSetRequest {
    uint32_t mode_;          // new mode (0/1/2)
    char     custom_ip_[20]; // used only when mode_==2
    uint8_t  pad_[232];      // 4+20+232 = 256
};
static_assert(sizeof(DnsSetRequest) == 256);

// ── Proxy Settings ─────────────────────────────────────────────────────────
// Flow:
//   1. Shell calls GetConfig on connect → ProxyConfig.
//   2. User picks Off/Auto/Manual → SetConfig → compositor writes
//      /etc/profile.d/proxy.sh and signals running sessions.
//   3. ConfigChanged broadcast fires so all panels stay in sync.

enum class ProxyOpcode : uint32_t {
    GetConfig     = 0x01, // → ProxyConfig
    SetConfig     = 0x02, // ProxyConfig →
    ConfigChanged = 0x03, // broadcast → ProxyConfig
};

struct ProxyConfig {
    uint32_t mode_;          // 0=Off, 1=Auto (PAC/WPAD), 2=Manual
    char     pac_url_[48];   // PAC URL used in Auto mode
    char     http_host_[32]; // proxy hostname for Manual mode
    uint16_t http_port_;     // HTTP proxy port
    uint16_t https_port_;    // HTTPS proxy port (same host)
    char     no_proxy_[64];  // comma-sep bypass list, e.g. "localhost,10.0.0.0/8"
    uint8_t  pad_[104];      // 4+48+32+2+2+64+104 = 256
};
static_assert(sizeof(ProxyConfig) == 256);

// ── Remote Login (SSH daemon) ──────────────────────────────────────────────
// Flow:
//   1. Shell calls GetState on connect → RemoteLoginState.
//   2. User toggles → SetEnabled → compositor runs `service sshd start/stop`
//      via the rc-script helper (no root prompt).
//   3. StateChanged broadcast fires when sshd starts/stops or session count
//      changes — shell refreshes the sub-label.

enum class RemoteLoginOpcode : uint32_t {
    GetState     = 0x01, // → RemoteLoginState
    SetEnabled   = 0x02, // RemoteLoginRequest →
    StateChanged = 0x03, // broadcast → RemoteLoginState
};

struct RemoteLoginState {
    uint32_t enabled_;       // 1 = sshd running
    uint32_t port_;          // listening port (default 22)
    uint32_t sessions_;      // active SSH session count
    char     bind_addr_[16]; // e.g. "0.0.0.0" or "::"
    uint8_t  pad_[228];      // 4+4+4+16+228 = 256
};
static_assert(sizeof(RemoteLoginState) == 256);

struct RemoteLoginRequest {
    uint32_t enabled_;  // 1 = start sshd, 0 = stop sshd
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(RemoteLoginRequest) == 256);

// ── File Sync ──────────────────────────────────────────────────────────────
// Bridges Syncthing / rsync jobs.  Compositor monitors the Syncthing REST
// API or an rsync pid-file directory and translates state into FileSyncEntry.

enum class FileSyncOpcode : uint32_t {
    ListJobs    = 0x01, // uint32_t page → FileSyncPage
    PauseJob    = 0x02, // FileSyncActionRequest →
    ResumeJob   = 0x03, // FileSyncActionRequest →
    JobsChanged = 0x04, // broadcast (no payload)
};

struct FileSyncEntry {
    char     name_[28];    // job/folder display name
    char     path_[24];    // local root path
    uint32_t state_;       // 0=up-to-date, 1=syncing, 2=paused, 3=error
    uint32_t progress_;    // 0-100 when syncing
    uint8_t  pad_[4];      // 28+24+4+4+4 = 64
};
static_assert(sizeof(FileSyncEntry) == 64);

struct FileSyncPage {
    uint32_t      page_;
    uint32_t      total_;
    uint32_t      count_;
    uint32_t      has_more_;
    FileSyncEntry entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(FileSyncPage) <= 256);

struct FileSyncActionRequest {
    char    name_[64];   // job name to pause / resume
    uint8_t pad_[192];   // 256
};
static_assert(sizeof(FileSyncActionRequest) == 256);

// ── Wake-on-LAN ────────────────────────────────────────────────────────────
// com.freebsdx.WakeOnLan — send magic packets and manage saved targets.

enum class WakeOnLanOpcode : uint32_t {
    Send         = 0x01, // WakeOnLanRequest{mac_} → ack
    ListTargets  = 0x02, // uint32_t page → WakeOnLanPage
    AddTarget    = 0x03, // WakeOnLanTarget → ack
    RemoveTarget = 0x04, // WakeOnLanRemoveRequest{name_} → ack
};

struct WakeOnLanRequest {
    char    mac_[18];   // "AA:BB:CC:DD:EE:FF\0"
    uint8_t pad_[238];  // 18+238 = 256
};
static_assert(sizeof(WakeOnLanRequest) == 256);

struct WakeOnLanTarget {
    char    name_[64];
    char    mac_[18];
    uint8_t pad_[174];  // 64+18+174 = 256
};
static_assert(sizeof(WakeOnLanTarget) == 256);

struct WakeOnLanPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    char     name_[64];
    char     mac_[18];
    uint8_t  pad_[158]; // 16+64+18+158 = 256
};
static_assert(sizeof(WakeOnLanPage) == 256);

struct WakeOnLanRemoveRequest {
    char    name_[64];
    uint8_t pad_[192];  // 64+192 = 256
};
static_assert(sizeof(WakeOnLanRemoveRequest) == 256);

// ── DNS Config ─────────────────────────────────────────────────────────────
// com.freebsdx.DnsConfig — resolver settings and cache flush.

enum class DnsConfigOpcode : uint32_t {
    GetConfig     = 0x01, // → DnsConfig
    SetConfig     = 0x02, // DnsConfig → ack
    Flush         = 0x03, // → ack
    ConfigChanged = 0x04, // broadcast: DnsConfig
};

struct DnsResolverConfig {
    char     primary_[64];   // primary DNS IP or hostname
    char     secondary_[64];
    uint32_t doh_enabled_;   // 1 = DNS-over-HTTPS
    char     doh_url_[120];  // DoH server URL
    uint8_t  pad_[4];        // 64+64+4+120+4 = 256
};
static_assert(sizeof(DnsResolverConfig) == 256);

// ── Network Shares ─────────────────────────────────────────────────────────
// com.freebsdx.NetworkShare — NFS folders (Windows's are opened in Files: FilesOpcode::ShareOpen).

enum class NetworkShareMountOpcode : uint32_t {
    ListShares   = 0x01, // uint32_t page → NetworkShareMountPage
    Mount        = 0x02, // NetworkShareMountRequest → ack
    Unmount      = 0x03, // NetworkShareRequest{share_id_} → ack
    ShareChanged = 0x04, // broadcast (no payload — shell re-fetches)
};

struct NetworkShareMountPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    uint32_t share_id_;
    uint32_t protocol_;    // 0=SMB, 1=NFS
    uint32_t mounted_;
    char     host_[48];
    char     share_[48];
    char     mountpoint_[80];
    uint8_t  pad_[44];     // 28+48+48+80+44 = 248 ≤ 256
};
static_assert(sizeof(NetworkShareMountPage) <= 256);

struct NetworkShareMountRequest {
    char     host_[64];
    char     share_[64];
    char     mountpoint_[64];
    char     user_[32];      // not used
    char     password_[28];  // not used
    uint32_t protocol_;     // 1=NFS; 0 (SMB) is refused
    uint8_t  pad_[0];       // 64+64+64+32+28+4 = 256
};
static_assert(sizeof(NetworkShareMountRequest) == 256);

struct NetworkShareRequest {
    uint32_t share_id_;
    uint8_t  pad_[252];
};
static_assert(sizeof(NetworkShareRequest) == 256);

// ── Saved Wi-Fi Networks ────────────────────────────────────────────────────
// com.freebsdx.SavedWifi — known/remembered network list, independent of the
// live scan+connect flow in NetworkOpcode.
//
// Flow:
//   1. Shell calls ListSaved(page) → paged SavedWifiPage.
//   2. User toggles auto-connect → SetAutoConnect(SavedWifiAutoConnectRequest) → ack.
//   3. User taps Forget → ForgetNetwork(SavedWifiForgetRequest) → ack + broadcast.
//   4. Compositor broadcasts SavedListChanged on save/forget elsewhere
//      (no payload — shell re-fetches).

enum class SavedWifiOpcode : uint32_t {
    ListSaved        = 0x01, // uint32_t page → SavedWifiPage
    SetAutoConnect   = 0x02, // SavedWifiAutoConnectRequest → ack
    ForgetNetwork    = 0x03, // SavedWifiForgetRequest → ack + broadcast
    SavedListChanged = 0x04, // broadcast (no payload — shell re-fetches)
};

struct SavedWifiPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    char     ssid_[32];
    uint32_t security_type_;  // 0=open, 1=WPA2, 2=WPA3
    uint32_t auto_connect_;   // 1 = auto-connect enabled
    uint32_t last_connected_; // unix timestamp; 0 if never
    uint8_t  pad_[196];       // 16+32+12+196 = 256
};
static_assert(sizeof(SavedWifiPage) == 256);

struct SavedWifiAutoConnectRequest {
    char     ssid_[32];
    uint32_t auto_connect_;
    uint8_t  pad_[220]; // 32+4+220 = 256
};
static_assert(sizeof(SavedWifiAutoConnectRequest) == 256);

struct SavedWifiForgetRequest {
    char     ssid_[32];
    uint8_t  pad_[224]; // 32+224 = 256
};
static_assert(sizeof(SavedWifiForgetRequest) == 256);

// What SetAutoConnect and ForgetNetwork answer.
struct SavedWifiResult {
    uint32_t ok_;
    char     message_[124];   // why not, for the person
};
static_assert(sizeof(SavedWifiResult) == 128);

// ── com.freebsdx.Fetch ───────────────────────────────────────────────────────
// Network fetches for sandboxed apps (a Capsicum app can't open sockets). The
// compositor checks the URL against the calling app's host allowlist
// (xserver/fetch_policy.h) and relays it to the xfetch daemon, which does the
// HTTP(S) and keeps a disk cache; the body comes back as a read-only
// shared-memory fd attached to the reply (bodies outgrow a 256-byte payload).
constexpr uint32_t kSessionLook = 1; // SessionRestore: which there are, not taking them
constexpr uint32_t kTabBehind = 1;   // TabOpen: the new tab opened behind the one it's opened from
enum class FetchOpcode : uint32_t {
    Get              = 0x01,  // app → compositor: FetchRequest; reply FetchReply (+ fd when ok)
    Connect          = 0x02,  // app → compositor: NetConnectRequest; reply NetConnectReply (+ socket when ok)
    // Browsing goes on in a new process (one per site: see fetch_broker.cc). The browser
    // attaches what to carry on with (its own format: where to go, its history); the
    // compositor has the shell start the Browser with "xweb-handoff:<token>" and answers
    // with FetchReply Ok once the new process has taken it (Unavailable if it can't).
    Handoff          = 0x03,
    // The new process: FetchRequest.url_ is the token; reply FetchReply Ok + fd with
    // what was handed over. Once only. Its window takes the old one's place.
    TakeHandoff      = 0x04,
    // The Browser's tabs (one process each): a new tab, its state attached as Handoff's; this one
    // stays, the new one goes right after it in the group, shown in its place (or, with
    // FetchRequest.flags_ kTabBehind, behind it). Reply Ok once it has.
    TabOpen          = 0x05,
    // Show tab FetchRequest.flags_ of this one's group in its place. Reply Ok.
    TabShow          = 0x06,
    // This one's group: reply Ok + fd "<own index> <id> <id>...\n" (each tab's id, its own
    // while it's open) then a title a line. Unavailable for one that's being closed.
    TabList          = 0x07,
    // Tab (flags_ >> 16) of this one's group moved to (flags_ & 0xffff). Reply Ok.
    TabMove          = 0x08,
    // The Browser's downloads, kept by the compositor (so closing the tab doesn't end one):
    // the file goes in ~/Downloads as "<name>.part", streamed there by xfetch (no size
    // limit), and is renamed to its name when it's all come. The browser and xwebview only.
    // Download: FetchRequest (flags_ kFetchCookies as for a page), the attached descriptor
    // holding "<url>\n<file name it suggests>\n"; reply Ok + fd "<id>\n<file name>\n".
    Download         = 0x09,
    // Every download since the compositor started: reply Ok + fd, a line each, newest
    // first: "<id>\t<state>\t<received>\t<total>\t<file name>\n" (state: DownloadState;
    // total 0 if unknown).
    DownloadList     = 0x0A,
    DownloadCancel   = 0x0B,  // FetchRequest.flags_ = the id. Reply Ok.
    // FetchRequest.flags_ = the id: the shell opens the finished file (kDownloadOpenFile in
    // url_[0]) with its app, or the Downloads folder in Files. Reply Ok.
    DownloadOpen     = 0x0C,
    // The Browser's tabs kept for later (the browser and xwebview only). TabState: this
    // tab's state attached (as Handoff's), sent as each page is shown; the open tabs' are
    // kept in the Browser's data folder, browser/session. Reply Ok.
    TabState         = 0x0D,
    // Close the tab of this one's group with the id FetchRequest.flags_: its state goes on
    // the closed tabs (25 at most) to be opened again, the next is shown in its place if it
    // was in front, and its process ends (SurfaceClosed; made to if it doesn't). Reply Ok;
    // BadRequest if there's no such tab, or it's the only one (that's closing the window).
    TabClose         = 0x0E,
    // The tab closed last, taken off that list: reply Ok + fd, its state; Unavailable if none.
    TabReopen        = 0x0F,
    // The tabs open when the Browser last ended suddenly (it or the desktop crashed, the
    // power went): a window closed, or a session ended, leaves none. For the first tab
    // of a Browser started with no other open, and the one that takes its place. Reply Ok + fd,
    // "<length>\n<state>" for each; Unavailable if none. With FetchRequest.flags_
    // kSessionLook they're there to ask for again; without, they're the asker's now.
    SessionRestore   = 0x13,
    // Every site's cookies gone (the Browser's settings; the browser only). Reply Ok.
    ClearCookies     = 0x14,
    // A page's WebSocket (the browser and xwebview only): FetchRequest (flags_ kFetchCookies
    // to send the page's site's cookies), the attached descriptor holding "<ws(s) url>\n
    // <origin>\n<protocols, comma-separated>\n". Reply Ok + a stream socket carrying the
    // connection's messages (shared/web_socket_stream.h); xfetch says there whether it opened.
    // The compositor passes the request on to xfetch as a Get with kFetchWebSocket, the
    // socket's other end attached.
    WebSocket        = 0x15,
    // The pages' files kept between visits (kFetchKeep) gone: the Browser's settings; the
    // browser only. Reply Ok.
    ClearKept        = 0x16,
    ProviderRegister = 0x10,  // xfetch → compositor: "I serve com.freebsdx.Fetch"
    ProviderReply    = 0x11,  // xfetch → compositor: FetchReply (+ fd) for a relayed Get
    // xfetch → compositor, for a kFetchDownload: FetchReply.size_ = the whole size, once
    // it's known (Content-Length).
    ProviderProgress = 0x12,
};

enum class FetchStatus : int32_t {
    Ok           = 0,
    Denied       = 1,   // host not allowed for this app
    NetworkError = 2,
    TooLarge     = 3,
    Unavailable  = 4,   // no fetch daemon
    BadRequest   = 5,
    HttpError    = 6,   // non-2xx; http_status_ says which
    // A kFetchNavigate that's a file to keep, not a page to show (an attachment, or a type
    // the engine doesn't show): nothing more of it is fetched. The attached body is
    // "<final url>\n<content type>\n<size, or empty>\n<the file name it gives, or empty>\n".
    Download     = 7,
    Cancelled    = 8,   // a Download kDownloadAskWhere: the user didn't pick a place
};

enum class DownloadState : uint32_t { Active = 0, Done = 1, Failed = 2, Cancelled = 3 };
inline constexpr char kDownloadOpenFile = 'f';   // DownloadOpen: the file, not its folder

// FetchRequest flags. kFetchWeb: browsing, for the one client allowed to (see
// fetch_policy.h): any public host, redirects followed, and a body that starts with
// "<final url>\n<content type>\n", kept whatever the HTTP status.
inline constexpr uint32_t kFetchWeb = 1;
// With kFetchWeb, for addresses too long for url_: the attached descriptor holds it.
inline constexpr uint32_t kFetchUrlInFd = 2;
// With kFetchWeb, a form's POST: the attached descriptor holds
// "<url>\n<content type>\n<body>", and url_ is unused.
inline constexpr uint32_t kFetchPost = 4;
// With kFetchWeb: send and keep cookies. Our engine sets it for pages, forms and files
// from the same site as the page; anything else goes without, so no third party tracks.
inline constexpr uint32_t kFetchCookies = 8;
// With kFetchWeb, a script's request (fetch, XMLHttpRequest): the attached descriptor
// holds "<method>\n<url>\n" then "Name: value\n" header lines, a blank line, and the
// body; url_ is unused. The reply's body starts "<final url>\n<content type>\n<n>\n"
// and then n bytes of response headers ("name: value\r\n"; never Set-Cookie).
inline constexpr uint32_t kFetchScript = 16;
// With kFetchWeb and kFetchCookies, document.cookie: nothing goes to the network. The
// attached descriptor holds "<page url>\nR" to read the cookies a script there may see
// (not HttpOnly ones), or "<page url>\nW<what the script assigned>" to set one; url_ is
// unused. The reply's body is "<page url>\ntext/plain\n" and, for a read,
// "name=value; name=value" as document.cookie gives it.
inline constexpr uint32_t kFetchDocCookie = 32;
// From the compositor to xfetch only (an app's own is dropped): a host the app's bundle
// names and the user allowed. https, public addresses, no redirects, nothing cached.
inline constexpr uint32_t kFetchAppHost = 64;
// With kFetchWeb, a page being gone to: one that's a file to keep is answered Download.
inline constexpr uint32_t kFetchNavigate = 128;
// From the compositor to xfetch only: a download. The attached descriptor is the file to
// write it to, which holds "<url>\n" to start with (read, then emptied). Gone from its
// folder (cancelled): the transfer stops.
inline constexpr uint32_t kFetchDownload = 256;
// Download: the user picks where it goes (the shell's save dialog, the name suggested,
// in ~/Downloads to start with), not straight into ~/Downloads. Cancelled if they don't.
inline constexpr uint32_t kDownloadAskWhere = 512;
// From the compositor to xfetch only (an app's own is dropped): every cookie forgotten,
// and the jar's file emptied. Nothing goes to the network.
inline constexpr uint32_t kFetchClearCookies = 1024;
// From the compositor to xfetch only (an app's own is dropped): a page's WebSocket. The
// attached descriptor is xfetch's end of the stream (shared/web_socket_stream.h), its 'R'
// request first. Nothing is replied: what becomes of it is said on the stream.
inline constexpr uint32_t kFetchWebSocket = 2048;
// With kFetchWeb, a page's file (script, style sheet, picture, font), not the page: it may
// come from the ones kept between visits, and be kept, as its server allows. Alone or with
// kFetchScript (a GET with no more than a Referer). The compositor passes it on with the
// site whose page it's for in url_, the address always in the descriptor (the files are
// kept apart by site), or drops it where it doesn't know the site.
inline constexpr uint32_t kFetchKeep = 4096;
// From the compositor to xfetch only (an app's own is dropped): the kept files all removed.
inline constexpr uint32_t kFetchClearKept = 8192;
// With kFetchWeb and kFetchCookies, a page's localStorage, kept between the browser's runs:
// asked for as kFetchDocCookie, "<page url>\nR" for all that its address keeps, or "<page
// url>\nW<changes>" for what its scripts changed (both as in shared/site_storage.h). The
// reply's body is "<page url>\ntext/plain\n" and, for a read, what's kept. For the
// process's own site only; ClearCookies empties it too. "<page url>\nI<request>" is for its
// IndexedDB, kept apart: what's asked and answered is as in xweb's script_idb.h.
inline constexpr uint32_t kFetchDocStorage = 16384;
// With kFetchScript, and without kFetchKeep: the answer may come as it arrives. When it
// does, the reply comes once the response's headers are in and its body has begun:
// FetchReply.streamed_ is 1 and the descriptor is a stream socket carrying the rest
// (shared/fetch_stream.h). An answer with no body, or one that failed before it, comes
// the usual way, whole.
inline constexpr uint32_t kFetchStream = 32768;
// From the compositor to xfetch only, with kFetchWeb: the language to ask the site for, its
// number (shared/web_identity.h) in these bits.
inline constexpr uint32_t kFetchLanguageShift = 16;
inline constexpr uint32_t kFetchLanguageMask = 0xFu << kFetchLanguageShift;

struct FetchRequest {
    uint32_t flags_;
    char     url_[252];   // NUL-terminated
};
static_assert(sizeof(FetchRequest) == 256);

struct FetchReply {
    int32_t  status_;       // FetchStatus
    uint32_t http_status_;
    uint64_t size_;         // body bytes in the attached fd
    uint32_t from_cache_;
    uint32_t streamed_;     // 1: the descriptor is a stream (kFetchStream), not the whole body
    uint8_t  pad_[232];
};
static_assert(sizeof(FetchReply) == 256);

// A TCP connection to a port the app's policy allows (fetch_policy::mayConnect):
// the compositor resolves and connects, the app gets only that socket.
struct NetConnectRequest {
    uint16_t port_;
    uint16_t pad_;
    char     host_[252];   // NUL-terminated
};
static_assert(sizeof(NetConnectRequest) == 256);

struct NetConnectReply {
    int32_t status_;       // FetchStatus
    char    error_[252];   // why it failed
};
static_assert(sizeof(NetConnectReply) == 256);

}  // namespace fbx::shared
