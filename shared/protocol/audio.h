#pragma once

// XBus services: audio, microphone, sounds and captions.
// Part of shared/protocol.h (review #10), which includes every part.

#include "shared/protocol/core.h"

namespace fbx::shared {

// ─── Audio Service (com.freebsdx.Audio) ──────────────────────────────────────
// OSS /dev/dsp streaming + /dev/mixer volume control + per-stream volume scaling.
//
// Flow:
//   1. App calls OpenStream (sends SHM fd via SCM_RIGHTS) → gets stream_id.
//   2. App mixes PCM into the SHM ring buffer; compositor reads and blends.
//   3. Settings calls GetVolume / SetVolume / ListSinks / ListStreams.
//   4. Media keys route AudioVolumeUp/Down/Mute → adjustVolume / toggleMute.

enum class AudioOpcode : uint32_t {
    OpenStream     = 0x01,  // AudioStreamRequest + SCM_RIGHTS fd → stream_id
    CloseStream    = 0x02,  // uint32_t stream_id in payload
    ListSinks      = 0x03,  // uint32_t page → AudioDevicePage (output devices)
    ListSources    = 0x04,  // uint32_t page → AudioDevicePage (capture devices)
    SetDefaultSink = 0x05,  // AudioDeviceRequest: set default output path
    GetVolume      = 0x06,  // → AudioVolumeState (master OSS mixer level)
    SetVolume      = 0x07,  // AudioVolumeRequest: set master + optional mute
    SetAppVolume   = 0x08,  // AudioAppVolumeRequest: per-stream volume 0-100
    ListStreams     = 0x09,  // uint32_t page → AudioStreamPage (active streams)
    Mute           = 0x0A,  // AudioVolumeRequest.muted_=1 or toggle
    VolumeChanged  = 0x0B,  // broadcast: master volume or device changed
    // The microphone, through the desktop (as an output is): AudioInputRequest →
    // AudioInputReply + SCM_RIGHTS fd when status_ is Ok. The fd is read: 16-bit
    // little-endian samples, channels_ interleaved, at sample_rate_, from the input
    // chosen (the built-in one, or a headset's while it's connected), as long as it's
    // open; closing it stops the recording. Needs the microphone permission; refused
    // while the microphone is blocked (Privacy), and closed when it's blocked later.
    OpenInput        = 0x0C,
    SetDefaultSource = 0x0D,  // AudioDeviceRequest: the input to use ("" = automatic); the desktop's own parts only
    // No payload, a bare reply. The Assistant's listen ended: a headset whose button
    // began it (its voice-recognition button opens the Assistant listening, as Super+H
    // does) is told, and stops showing it.
    VoiceRecognitionOff = 0x0E,
};

enum class AudioInputStatus : uint32_t {
    Ok       = 0,
    Blocked  = 1,   // the microphone is blocked (Privacy)
    Denied   = 2,   // this app may not use it
    NoDevice = 3,   // no input to record from
    Failed   = 4,   // it couldn't be opened
};

struct AudioInputRequest {      // 256 bytes
    uint32_t sample_rate_;      // wanted, 8000-48000 (0: 16000)
    uint32_t channels_;         // 1 or 2 (0: 1)
    uint8_t  pad_[248];
};
static_assert(sizeof(AudioInputRequest) == 256);

struct AudioInputReply {        // ≤ 256
    uint32_t status_;           // AudioInputStatus
    uint32_t sample_rate_;      // what the fd carries
    uint32_t channels_;
    char     name_[40];         // the input's, e.g. "Built-in Microphone", "QCY-T13"
    char     path_[16];         // "/dev/dsp", "bt:84ac6044106d"
    uint8_t  pad_[188];
};
static_assert(sizeof(AudioInputReply) == 256);

// Describes one OSS audio device (output or capture).
struct AudioDevice {            // 64 bytes
    char     name_[40];         // human-readable, e.g. "Built-in Output"
    char     path_[16];         // e.g. "/dev/dsp0"
    uint32_t is_default_;       // bit 0: currently selected default (an input: the one in use);
                                // bit 1 (inputs): the user's choice, not automatic
    uint32_t channels_;         // 2 = stereo
};
static_assert(sizeof(AudioDevice) == 64);

// Paged device response — one device per page.
struct AudioDevicePage {        // 80 bytes ≤ 256
    uint32_t   page_;
    uint32_t   total_;
    uint32_t   has_more_;
    uint32_t   valid_;
    AudioDevice device_;
};
static_assert(sizeof(AudioDevicePage) <= 256);

struct AudioDeviceRequest {     // 256 bytes
    char    path_[252];         // /dev/dsp path to make default
    uint8_t _pad[4];
};
static_assert(sizeof(AudioDeviceRequest) == 256);

struct AudioVolumeState {       // ≤ 256
    uint32_t volume_;           // 0-100 master level
    uint32_t muted_;            // 1 = currently muted
    char     sink_path_[16];    // active default sink path
    uint8_t  pad_[228];
};
static_assert(sizeof(AudioVolumeState) <= 256);

struct AudioVolumeRequest {     // 256 bytes
    uint32_t volume_;           // 0-100 (above 0 also unmutes); 0xFF = leave unchanged
    uint32_t muted_;            // 1=mute, 0=unmute, 0xFF = leave unchanged (toggle: Mute)
    uint8_t  pad_[248];
};
static_assert(sizeof(AudioVolumeRequest) == 256);

struct AudioAppVolumeRequest {  // 256 bytes
    uint32_t stream_id_;        // from OpenStream response
    uint32_t volume_;           // 0-100 per-stream scalar
    uint8_t  pad_[248];
};
static_assert(sizeof(AudioAppVolumeRequest) == 256);

// Describes one open audio stream.
struct AudioStreamInfo {        // 64 bytes
    uint32_t stream_id_;
    uint32_t volume_;           // current per-stream volume 0-100
    char     app_name_[56];     // app identifier or "Unknown"
};
static_assert(sizeof(AudioStreamInfo) == 64);

// Paged stream response — one stream per page.
struct AudioStreamPage {        // 80 bytes ≤ 256
    uint32_t       page_;
    uint32_t       total_;
    uint32_t       has_more_;
    uint32_t       valid_;
    AudioStreamInfo stream_;
};
static_assert(sizeof(AudioStreamPage) <= 256);

struct AudioStreamRequest {
    uint32_t sample_rate_; // e.g. 44100
    uint32_t channels_;    // e.g. 2
    uint32_t bit_depth_;   // e.g. 16
    uint32_t buffer_size_; // Size of the SHM ring buffer
    // The client also passes a file descriptor via SCM_RIGHTS during this request
    uint32_t flags_;       // kAudioStream*; 0 from clients before them
};

// The ring starts with an AudioRingHeader the mixer keeps up to date, and what it has
// played it leaves silent: a client can see where playing is (to write ahead of it, and
// keep pictures in time with it), and running dry is silence, not the ring again.
inline constexpr uint32_t kAudioStreamClocked = 1;

struct AudioRingHeader {
    uint64_t played_samples;   // samples (not frames: both channels) played since it opened
    uint64_t reserved_[7];
};
static_assert(sizeof(AudioRingHeader) == 64);

// ── Media Player ─────────────────────────────────────────────────────────────
// Service name: "com.freebsdx.MediaPlayer"
//
// Client → compositor:
//   ReportState  — active player pushes its current state (compositor stores + broadcasts)
//   Play/Pause/Stop/Next/Previous/Seek/SetVolume — relayed as broadcasts to all clients
// Compositor → all clients (broadcasts):
//   StateChanged — current playback state (sent after ReportState or command)
//   MediaKey     — XF86 media key pressed (key_ field: 0=play/pause,1=stop,2=next,3=prev)

enum class MediaPlayerOpcode : uint32_t {
    Play        = 0x01,
    Pause       = 0x02,
    Stop        = 0x03,
    Next        = 0x04,
    Previous    = 0x05,
    Seek        = 0x06,
    SetVolume   = 0x07,
    ReportState = 0x08, // app → compositor: update stored state + broadcast
    MediaKey    = 0xFE, // broadcast: XF86 media key (key_ = 0/1/2/3)
    StateChanged= 0xFF, // broadcast: playback state changed
};

struct MediaPlayerState { // 256 bytes
    char     title_[80];       //  80
    char     artist_[60];      //  60
    char     album_[40];       //  40  → 180
    uint32_t position_ms_;     //   4
    uint32_t duration_ms_;     //   4
    uint32_t volume_;          //   4  → 192  (0-100)
    uint8_t  is_playing_;      //   1
    uint8_t  shuffle_;         //   1
    uint8_t  repeat_;          //   1
    uint8_t  _pad1;            //   1  → 196
    uint8_t  _pad[60];         //  60  → 256
};
static_assert(sizeof(MediaPlayerState) == 256);

struct MediaPlayerSeekRequest { // 256 bytes
    uint32_t position_ms_;
    uint8_t  _pad[252];
};
static_assert(sizeof(MediaPlayerSeekRequest) == 256);

struct MediaPlayerVolumeRequest { // 256 bytes
    uint32_t volume_; // 0-100
    uint8_t  _pad[252];
};
static_assert(sizeof(MediaPlayerVolumeRequest) == 256);

struct MediaPlayerKeyRequest { // 256 bytes
    uint32_t key_; // 0=play/pause, 1=stop, 2=next, 3=prev
    uint8_t  _pad[252];
};
static_assert(sizeof(MediaPlayerKeyRequest) == 256);

// ── Microphone Mute ───────────────────────────────────────────────────────────
// com.freebsdx.MicMute — global hardware-level microphone kill-switch.
// Distinct from per-app Privacy mic access: this cuts the capture path in the
// compositor regardless of which app has a mic grant.
//
// Flow:
//   1. xshell calls GetState on connect.
//   2. SetMuted toggles the compositor's global capture gate.
//   3. StateChanged broadcast fires after any toggle (own or other clients).

enum class MicMuteOpcode : uint32_t {
    GetState   = 0x01, // → MicMuteState
    SetMuted   = 0x02, // MicMuteRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: MicMuteState
};

struct MicMuteState {
    uint32_t muted_;    // 1 = mic muted (capture gated off)
    uint8_t  pad_[252]; // 4+252 = 256
};
static_assert(sizeof(MicMuteState) == 256);

struct MicMuteRequest {
    uint32_t muted_;
    uint8_t  pad_[252];
};
static_assert(sizeof(MicMuteRequest) <= 256);

// ── Audio Output ──────────────────────────────────────────────────────────────
// com.freebsdx.AudioOutput — enumerate and switch audio sink devices.
// Complements the volume slider already in QS; lets the user pick which output
// device is active (speakers, headphones, HDMI, Bluetooth sink, etc.).
//
// Flow:
//   1. xshell calls ListSinks on connect to populate the pill row.
//   2. SetActiveSink sends the desired sink id_[].
//   3. SinkChanged broadcast fires when the active sink changes externally
//      (e.g. headphones plugged in).

enum class AudioOutputOpcode : uint32_t {
    ListSinks     = 0x01, // page (uint32) → AudioSinkPage
    SetActiveSink = 0x02, // AudioSinkSelectRequest → ack + broadcast
    SinkChanged   = 0x03, // broadcast: AudioSinkPage (page 0, refreshed list)
};

struct AudioSinkEntry {     // 64 B
    char     name_[48];     // display name, e.g. "Built-in Speakers"
    char     id_[12];       // opaque sink identifier (null-terminated)
    uint32_t active_;       // 1 = currently selected output
};                          // 48+12+4 = 64
static_assert(sizeof(AudioSinkEntry) == 64);

struct AudioSinkPage {
    uint32_t       page_;
    uint32_t       total_;
    uint32_t       count_;     // 0–3
    uint32_t       has_more_;
    AudioSinkEntry entries_[3]; // 3 × 64 = 192
};                              // 16 + 192 = 208 ≤ 256
static_assert(sizeof(AudioSinkPage) <= 256);

struct AudioSinkSelectRequest {
    char    id_[12];        // sink id_ to activate
    uint8_t pad_[244];      // 12+244 = 256
};
static_assert(sizeof(AudioSinkSelectRequest) <= 256);

// ── Audio Routing ──────────────────────────────────────────────────────────
// Flow:
//   1. Shell calls ListRoutes (paged) on connect → AudioRoutePage per page.
//   2. User clicks ▶ to cycle output device → SetRoute → compositor reroutes
//      PipeWire/PulseAudio sink-input to the next available device.
//   3. RoutesChanged broadcast (no payload) when apps start/stop or device
//      plugged/unplugged — shell re-polls.

enum class AudioRoutingOpcode : uint32_t {
    ListRoutes    = 0x01, // uint32_t page → AudioRoutePage
    SetRoute      = 0x02, // AudioRouteSetRequest →
    RoutesChanged = 0x03, // broadcast (no payload — shell re-polls)
};

struct AudioRouteEntry {
    char     app_id_[32];     // PipeWire/PulseAudio sink-input id
    char     app_name_[24];   // display name
    char     device_name_[32];// current output device label
    uint32_t device_idx_;     // current device index (0-based)
    uint32_t device_count_;   // total available output devices
    // 32+24+32+4+4 = 96 bytes
};
static_assert(sizeof(AudioRouteEntry) == 96);

struct AudioRoutePage {
    uint32_t        page_;
    uint32_t        total_;
    uint32_t        count_;
    uint32_t        has_more_;
    AudioRouteEntry entries_[2]; // 16 + 2×96 = 208 ≤ 256
};
static_assert(sizeof(AudioRoutePage) <= 256);

struct AudioRouteSetRequest {
    char     app_id_[32];   // target sink-input id
    uint32_t device_idx_;   // new device index (compositor wraps via modulo)
    uint8_t  pad_[220];     // 32+4+220 = 256
};
static_assert(sizeof(AudioRouteSetRequest) == 256);

// ── Bluetooth Audio ────────────────────────────────────────────────────────
// com.freebsdx.BtAudio — paired BT audio device list and connection control.

enum class BtAudioOpcode : uint32_t {
    ListDevices   = 0x01, // uint32_t page → BtAudioPage
    Connect       = 0x02, // BtAudioRequest → ack
    Disconnect    = 0x03, // BtAudioRequest → ack
    DeviceChanged = 0x04, // broadcast (no payload — shell re-fetches)
};

struct BtAudioPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t has_more_;
    uint32_t valid_;
    char     address_[18];     // "AA:BB:CC:DD:EE:FF\0"
    char     name_[46];        // product name
    uint32_t connected_;       // 1 = currently connected
    uint32_t battery_pct_;     // 0–100, 255 = unknown
    uint32_t codec_;           // 0=SBC, 1=AAC, 2=aptX, 3=aptX-HD, 4=LDAC
    uint8_t  pad_[164];        // 16+18+46+12+164 = 256
};
static_assert(sizeof(BtAudioPage) == 256);

struct BtAudioRequest {
    char     address_[18];
    uint8_t  pad_[238];
};
static_assert(sizeof(BtAudioRequest) == 256);

// ── Audio EQ ──────────────────────────────────────────────────────────────
// com.freebsdx.AudioEq — 5-band parametric EQ with preset support.

enum class AudioEqOpcode : uint32_t {
    GetEq        = 0x01, // no payload → AudioEqConfig
    SetEq        = 0x02, // AudioEqConfig → ack
    EqChanged    = 0x03, // broadcast: AudioEqConfig
};

struct AudioEqConfig {
    // gains_[0..4]: Bass, Low-mid, Mid, High-mid, Treble; range −12 to +12 dB (int8)
    int8_t   gains_[5];
    uint8_t  preset_;    // 0=Flat,1=BassBoost,2=Vocal,3=Gaming,4=Custom
    uint8_t  pad_[250];  // 5+1+250 = 256
};
static_assert(sizeof(AudioEqConfig) == 256);

// ── Spatial Audio ─────────────────────────────────────────────────────────
// com.freebsdx.SpatialAudio — head-tracked / surround upmix config.

enum class SpatialAudioOpcode : uint32_t {
    GetConfig     = 0x01, // no payload → SpatialAudioConfig
    SetConfig     = 0x02, // SpatialAudioConfig → ack
    ConfigChanged = 0x03, // broadcast: SpatialAudioConfig
};

struct SpatialAudioConfig {
    uint32_t enabled_;      // 1 = spatial audio on
    uint32_t mode_;         // 0=Stereo, 1=Surround, 2=Adaptive
    char     device_[64];   // current output device name (display only)
    uint8_t  pad_[184];     // 4+4+64+184 = 256
};
static_assert(sizeof(SpatialAudioConfig) == 256);

// ── System Sounds ───────────────────────────────────────────────────────────
// com.freebsdx.SystemSounds — UI/notification sound-effect volume & mute.

enum class SystemSoundsOpcode : uint32_t {
    GetState     = 0x01, // → SystemSoundsState
    SetState     = 0x02, // SystemSoundsRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: SystemSoundsState
};

struct SystemSoundsState {
    uint32_t enabled_;     // 1 = UI/notification sounds on
    uint32_t volume_pct_;  // 0–100
    uint8_t  pad_[248];    // 4+4+248 = 256
};
static_assert(sizeof(SystemSoundsState) == 256);

struct SystemSoundsRequest {
    uint32_t enabled_;
    uint32_t volume_pct_;
    uint8_t  pad_[248]; // 4+4+248 = 256
};
static_assert(sizeof(SystemSoundsRequest) == 256);

// ── Live Captions ────────────────────────────────────────────────────────────
// com.freebsdx.LiveCaptions — system-wide auto-generated captions overlay
// for audio played through any app.

enum class LiveCaptionsOpcode : uint32_t {
    GetState     = 0x01, // → LiveCaptionsState
    SetState     = 0x02, // LiveCaptionsRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: LiveCaptionsState
};

struct LiveCaptionsState {
    uint32_t enabled_;   // 1 = captions overlay on
    uint32_t position_;  // 0=Bottom, 1=Top
    uint32_t font_size_; // 0=S, 1=M, 2=L
    uint8_t  pad_[244];  // 4+4+4+244 = 256
};
static_assert(sizeof(LiveCaptionsState) == 256);

struct LiveCaptionsRequest {
    uint32_t enabled_;
    uint32_t position_;
    uint32_t font_size_;
    uint8_t  pad_[244]; // 4+4+4+244 = 256
};
static_assert(sizeof(LiveCaptionsRequest) == 256);

// ── Notification Sounds ─────────────────────────────────────────────────────
// com.freebsdx.NotifSound — per-app notification sound assignment.
//
// Flow:
//   1. Shell calls ListSounds(page) → paged NotifSoundPage.
//   2. User taps Cycle → SetSound(NotifSoundRequest) → ack + broadcast (advances
//      sound_id_ to the next preset, wrapping).
//   3. Compositor broadcasts SoundsChanged (no payload — shell re-fetches).

enum class NotifSoundOpcode : uint32_t {
    ListSounds    = 0x01, // uint32_t page → NotifSoundPage
    SetSound      = 0x02, // NotifSoundRequest → ack + broadcast
    SoundsChanged = 0x03, // broadcast (no payload — shell re-fetches)
};

struct NotifSoundPage {
    uint32_t page_;
    uint32_t total_;
    uint32_t valid_;
    uint32_t has_more_;
    char     app_name_[64];
    uint32_t sound_id_;   // 0=Default, 1=Chime, 2=Ping, 3=Silent
    uint8_t  pad_[172];   // 16+64+4+172 = 256
};
static_assert(sizeof(NotifSoundPage) == 256);

struct NotifSoundRequest {
    char     app_name_[64];
    uint32_t sound_id_;
    uint8_t  pad_[188]; // 64+4+188 = 256
};
static_assert(sizeof(NotifSoundRequest) == 256);

// ── Mono Audio ───────────────────────────────────────────────────────────────
// com.freebsdx.MonoAudio — accessibility: collapse stereo to mono and shift the
// left/right balance. Toggle + balance, mirrors the TrueTone state pattern.

enum class MonoAudioOpcode : uint32_t {
    GetState     = 0x01, // → MonoAudioState
    SetState     = 0x02, // MonoAudioRequest → ack + broadcast
    StateChanged = 0x03, // broadcast: MonoAudioState
};

struct MonoAudioState {
    uint32_t enabled_;   // 1 = play the same audio in both channels
    uint32_t balance_;   // 0-100, L↔R balance (50 = centered)
    uint8_t  pad_[248];  // 4+4+248 = 256
};
static_assert(sizeof(MonoAudioState) == 256);

struct MonoAudioRequest {
    uint32_t enabled_;
    uint32_t balance_;
    uint8_t  pad_[248]; // 4+4+248 = 256
};
static_assert(sizeof(MonoAudioRequest) == 256);

}  // namespace fbx::shared
