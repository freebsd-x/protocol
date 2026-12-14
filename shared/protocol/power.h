#pragma once

// XBus services: power, battery, thermal and idle.
// Part of shared/protocol.h (review #10), which includes every part.

#include "shared/protocol/core.h"

namespace fbx::shared {

// ─── Power Management ─────────────────────────────────────────────────────
// com.freebsdx.Power — suspend/resume/hibernate/reboot, lid policy, sleep timer
enum class PowerOpcode : uint32_t {
    GetPowerState   = 0x01,  // → PowerState (any app)
    Suspend         = 0x02,  // fire-and-forget (non-sandboxed)
    Hibernate       = 0x03,  // fire-and-forget (non-sandboxed)
    Reboot          = 0x04,  // fire-and-forget (non-sandboxed)
    SetLidPolicy    = 0x05,  // PowerLidPolicyRequest (non-sandboxed)
    GetLidPolicy    = 0x06,  // → PowerLidPolicyRequest (any app)
    SetSleepTimeout = 0x07,  // PowerSleepTimeoutRequest (non-sandboxed)
    GetSleepTimeout = 0x08,  // → PowerSleepTimeoutRequest (any app)
    PowerChanged    = 0x09,  // broadcast: AC↔battery state change
};

enum class PowerLidAction : uint32_t {
    DoNothing = 0,
    Suspend   = 1,
    Hibernate = 2,
    Shutdown  = 3,
};

struct PowerState {
    uint32_t on_ac_;          // 1 = plugged in, 0 = on battery
    uint32_t battery_life_;   // 0–100 %
    uint32_t battery_state_;  // 0=discharging, 1=charging, 2=full, 3=absent
    uint32_t time_remaining_; // minutes until empty; 0xFFFFFFFF = unknown
    uint8_t  pad_[240];
};
static_assert(sizeof(PowerState) <= 256);

struct PowerLidPolicyRequest {
    uint32_t action_;  // PowerLidAction
    uint8_t  pad_[252];
};
static_assert(sizeof(PowerLidPolicyRequest) <= 256);

struct PowerSleepTimeoutRequest {
    uint32_t seconds_;  // 0 = never sleep
    uint8_t  pad_[252];
};
static_assert(sizeof(PowerSleepTimeoutRequest) <= 256);

// ─── Game Mode ───────────────────────────────────────────────────────────────
// com.freebsdx.GameMode — performance burst for the foreground game process.
// When enabled the compositor: raises GPU/CPU scheduler priority for the
// active surface, switches to the Performance power profile, and suppresses
// non-priority notification popups until disabled.
//
// Flow:
//   1. xshell calls GetState on connect.
//   2. SetEnabled(1) activates Game Mode for the current foreground surface.
//   3. StateChanged is broadcast when the active app changes or mode is toggled.

enum class GameModeOpcode : uint32_t {
    GetState    = 0x01, // → GameModeState
    SetEnabled  = 0x02, // payload: GameModeEnableRequest (no response)
    StateChanged = 0x03, // broadcast: GameModeState
};

struct GameModeState {
    uint32_t enabled_;          // 1 = Game Mode active
    char     active_app_[32];   // name of the boosted app (empty if disabled)
    uint32_t elapsed_secs_;     // seconds since Game Mode was last enabled
    uint8_t  pad_[216];
};
static_assert(sizeof(GameModeState) == 256);

struct GameModeEnableRequest {
    uint32_t enabled_; // 1 = on, 0 = off
    uint8_t  pad_[252];
};
static_assert(sizeof(GameModeEnableRequest) <= 256);

// ─── Idle ─────────────────────────────────────────────────────────────────────
// com.freebsdx.Idle — nobody touching the machine: the screen dims, the lock screen
// comes up, the screen goes dark (delays: ScreenLock's and ScreenTimeout's). An app
// playing a video holds that off with Hold until Release, or until it's gone.

enum class IdleOpcode : uint32_t {
    GetState = 0x01, // → IdleState (any app)
    Hold     = 0x02, // → IdleState; once per client (any app)
    Release  = 0x03, // → IdleState
};

struct IdleState {
    uint32_t held_;   // 1 = something holds idle off
    uint32_t phase_;  // 0 = on, 1 = dimmed, 2 = off
    uint8_t  pad_[248];
};
static_assert(sizeof(IdleState) == 256);

// ─── Power Profiles ──────────────────────────────────────────────────────────
// com.freebsdx.PowerProfile — CPU frequency and C-state profiles.

enum class PowerProfileOpcode : uint32_t {
    GetProfile     = 0x01, // → PowerProfileState
    SetProfile     = 0x02, // PowerProfileRequest → ack + broadcast
    ProfileChanged = 0x03, // broadcast compositor → clients
    ListProfiles   = 0x04, // page in payload[0..3] → PowerProfilePage
    ProfilePage    = 0x05, // compositor → client
};

enum class PowerProfileLevel : uint32_t {
    Performance = 0,
    Balanced    = 1,
    PowerSaver  = 2,
    Emergency   = 3,
};

struct PowerProfileState {
    uint32_t profile_;        // PowerProfileLevel
    uint32_t cpu_freq_mhz_;   // current CPU freq (0 if unknown)
    uint32_t cpu_max_mhz_;    // max available freq (0 if unknown)
    uint32_t cpu_min_mhz_;    // min available freq (0 if unknown)
    uint8_t  pad_[240];
};
static_assert(sizeof(PowerProfileState) == 256);

struct PowerProfileRequest {
    uint32_t profile_;        // PowerProfileLevel
    uint8_t  pad_[252];
};
static_assert(sizeof(PowerProfileRequest) == 256);

struct PowerProfilePage {
    uint32_t page_;
    uint32_t total_;          // always 4 (Performance/Balanced/PowerSaver/Emergency)
    uint32_t profile_;        // PowerProfileLevel
    char     name_[32];
    char     description_[64];
    uint8_t  pad_[148];
};
static_assert(sizeof(PowerProfilePage) == 256);

// ─── Thermal ──────────────────────────────────────────────────────────────────
// com.freebsdx.Thermal — sysctl coretemp / amdtemp / hw.acpi.thermal readings.
//
// Flow:
//   1. xshell calls GetReadings on connect and every 5 s in the main loop.
//   2. ThermalService reads sysctl hw.acpi.thermal.tz*.temperature and
//      dev.cpu.*.temperature (coretemp/amdtemp) plus hw.acpi.fan.*.speed.
//   3. Results arrive as paged ThermalPage messages (6 readings per page).
enum class ThermalSensorOpcode : uint32_t {
    GetReadings = 0x01, // → paged ThermalPage (temp zones + fan sensors)
};

struct ThermalReading {
    char     label_[24];  // e.g. "CPU Core 0", "GPU", "Chassis", "Fan 0"
    int32_t  temp_c_;     // °C; INT32_MIN if this row is fan-only
    uint32_t fan_rpm_;    // RPM; 0 if not a fan sensor
};
static_assert(sizeof(ThermalReading) == 32);

struct ThermalPage {
    uint32_t       page_;
    uint32_t       total_;
    uint32_t       count_;       // readings in this page (0–6)
    uint32_t       has_more_;
    ThermalReading readings_[6]; // 6 × 32 = 192 bytes
};
static_assert(sizeof(ThermalPage) <= 256);

// ─── Battery Drain ────────────────────────────────────────────────────────────
// com.freebsdx.BatteryDrain — per-app energy-impact breakdown via powerd(8).
//
// Flow:
//   1. xshell calls ListDrain on connect and on DrainChanged broadcast.
//   2. RefreshDrain triggers a re-sample of powerd accounting tables.
//   3. DrainChanged broadcast fires after each refresh cycle.

enum class BatteryDrainImpact : uint32_t {
    Low    = 0,
    Medium = 1,
    High   = 2,
};

enum class BatteryDrainOpcode : uint32_t {
    ListDrain    = 0x01, // page (uint32) in payload → BatteryDrainPage
    RefreshDrain = 0x02, // → ack; triggers new powerd sample
    DrainChanged = 0x03, // broadcast: no payload (re-poll ListDrain)
};

struct BatteryDrainEntry {        // 64 B — no uint64_t, no alignment issues
    char     app_name_[32];       // application display name (null-terminated)
    uint32_t energy_pct_;         // 0–100: percentage of total battery drain
    uint32_t impact_;             // BatteryDrainImpact enum
    uint32_t pid_;                // process ID; 0 = unknown / not killable
    uint8_t  pad_[20];            // 32+4+4+4+20 = 64
};
static_assert(sizeof(BatteryDrainEntry) == 64);

struct BatteryDrainPage {
    uint32_t         page_;
    uint32_t         total_;
    uint32_t         count_;       // 0–3
    uint32_t         has_more_;
    BatteryDrainEntry entries_[3]; // 3 × 64 = 192 bytes
};
static_assert(sizeof(BatteryDrainPage) <= 256);

// ── Memory Pressure ───────────────────────────────────────────────────────────
// com.freebsdx.MemPressure — real-time RAM and swap snapshot.
// Compositor reads vm.stats.vm.* sysctls (FreeBSD) or /proc/meminfo (Linux).
// pressure_level_: 0=Normal, 1=Moderate, 2=Critical
// uint64_t fields placed first to satisfy 8-byte alignment with no padding.
//
// Flow:
//   1. xshell polls GetPressure every 5 s (no broadcast — purely pulled).

enum class MemPressureOpcode : uint32_t {
    GetPressure = 0x01, // → MemPressureState
};

struct MemPressureState {
    uint64_t total_kb_;        // total physical RAM in KiB
    uint64_t free_kb_;         // available (free + cache) RAM in KiB
    uint64_t swap_total_kb_;   // total swap space in KiB
    uint64_t swap_used_kb_;    // used swap in KiB
    uint32_t pressure_level_;  // 0=Normal, 1=Moderate, 2=Critical
    uint32_t page_faults_sec_; // major page faults per second
    uint8_t  pad_[216];        // 4×8 + 2×4 + 216 = 256
};
static_assert(sizeof(MemPressureState) == 256);

// ── Wake Lock ──────────────────────────────────────────────────────────────
// Flow:
//   1. Shell calls GetState on connect → WakeLockState.
//   2. User picks duration and toggles on → SetLock → compositor inhibits
//      the idle-sleep and dpms-blank timers for the requested duration.
//   3. StateChanged broadcast fires when the lock expires or is cleared.

enum class WakeLockOpcode : uint32_t {
    GetState     = 0x01, // → WakeLockState
    SetLock      = 0x02, // WakeLockRequest →
    StateChanged = 0x03, // broadcast → WakeLockState
};

struct WakeLockState {
    uint32_t active_;          // 1 = keep-awake currently active
    uint32_t remaining_secs_;  // 0 = indefinite; otherwise seconds left
    uint8_t  pad_[248];        // 4+4+248 = 256
};
static_assert(sizeof(WakeLockState) == 256);

struct WakeLockRequest {
    uint32_t active_;          // 1 = enable, 0 = cancel
    uint32_t duration_secs_;   // 900=15 min, 3600=1 h, 0=indefinite
    uint8_t  pad_[248];        // 256
};
static_assert(sizeof(WakeLockRequest) == 256);

// ── Energy Impact ──────────────────────────────────────────────────────────
// One-shot paged read — compositor samples powerd(8) / hwpmc data; no
// broadcast (polled by the shell every 5 s alongside GPU/thermal).

enum class EnergyOpcode : uint32_t {
    ListUsage = 0x01, // uint32_t page → EnergyPage (sorted by impact desc)
};

struct EnergyEntry {
    char     app_name_[32];  // process display name
    uint32_t impact_;        // 0=low, 1=medium, 2=high, 3=very high
    uint32_t wakeups_sec_;   // wakeups per second (avg over 10 s)
    uint32_t cpu_avg_pct_;   // CPU % over last 30 s
    uint8_t  pad_[20];       // 32+4+4+4+20 = 64
};
static_assert(sizeof(EnergyEntry) == 64);

struct EnergyPage {
    uint32_t    page_;
    uint32_t    total_;
    uint32_t    count_;
    uint32_t    has_more_;
    EnergyEntry entries_[3]; // 16 + 3×64 = 208 ≤ 256
};
static_assert(sizeof(EnergyPage) <= 256);

// ── Thermal Monitor ────────────────────────────────────────────────────────
// com.freebsdx.Thermal — CPU/GPU/NVMe thermal zones and fan control.

enum class ThermalOpcode : uint32_t {
    GetZones     = 0x01, // uint32_t page → ThermalZonePage
    SetFanMode   = 0x02, // ThermalFanRequest → ack
    ZonesChanged = 0x03, // broadcast: ThermalZonePage (page=0)
};

struct ThermalZonePage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    uint32_t zone_id_;
    uint32_t temp_c_;
    uint32_t fan_rpm_;     // 0 if no fan
    uint32_t fan_mode_;    // 0=auto, 1=manual
    uint32_t fan_pct_;     // 0–100 manual target
    char     label_[48];   // "CPU Package", "GPU", "NVMe 0"
    uint8_t  pad_[172];    // 36+48+172 = 256
};
static_assert(sizeof(ThermalZonePage) == 256);

struct ThermalFanRequest {
    uint32_t zone_id_;
    uint32_t fan_mode_;
    uint32_t fan_pct_;
    uint8_t  pad_[244];    // 12+244 = 256
};
static_assert(sizeof(ThermalFanRequest) == 256);

// ── Fast Charging ───────────────────────────────────────────────────────────
// com.freebsdx.FastCharging — battery fast-charge mode toggle.

enum class FastChargingOpcode : uint32_t {
    GetState     = 0x01, // → FastChargingState
    SetState     = 0x02, // FastChargingRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: FastChargingState
};

struct FastChargingState {
    uint32_t enabled_;       // 1 = fast charging on
    uint32_t charge_rate_w_; // current charge rate in watts (0 if not charging)
    uint8_t  pad_[248];      // 4+4+248 = 256
};
static_assert(sizeof(FastChargingState) == 256);

struct FastChargingRequest {
    uint32_t enabled_;
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(FastChargingRequest) == 256);

// ── Battery Health ───────────────────────────────────────────────────────────
// com.freebsdx.BatteryHealth — optimized charging + battery wear info.

enum class BatteryHealthOpcode : uint32_t {
    GetState     = 0x01, // → BatteryHealthState
    SetState     = 0x02, // BatteryHealthRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: BatteryHealthState
};

struct BatteryHealthState {
    uint32_t optimized_charging_; // 1 = optimized charging on (caps at ~80%)
    uint32_t health_pct_;         // 0-100, current max capacity vs. design capacity
    uint32_t cycle_count_;
    uint8_t  pad_[244];           // 4+4+4+244 = 256
};
static_assert(sizeof(BatteryHealthState) == 256);

struct BatteryHealthRequest {
    uint32_t optimized_charging_;
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(BatteryHealthRequest) == 256);

}  // namespace fbx::shared
