#pragma once

#include <cstdint>

namespace fbx::shared {

// ── Clock — com.freebsdx.Clock ────────────────────────────────────────────────
// Alarms and timers are kept and rung by the desktop, so they ring with the Clock app
// closed. That app sets them; the shell and the lock screen show the one that rings.

enum class ClockOpcode : uint32_t {
    List    = 0x01,   // nothing → ClockReply (count_) + fd: that many ClockItem
    Set     = 0x02,   // ClockItem (id_ 0: a new one) → ClockReply
    Remove  = 0x03,   // ClockAct → ClockReply
    Act     = 0x04,   // ClockAct → ClockReply
    Ringing = 0x05,   // nothing → ClockRinging
    Changed = 0xFF,   // → everyone: ask again
};

enum class ClockKind : uint8_t { Alarm = 0, Timer = 1 };
enum class ClockAction : uint32_t {
    Start = 1, Pause = 2, Reset = 3,    // a timer
    Snooze = 4, Stop = 5,               // what rings
};

struct ClockItem {
    uint32_t  id_;
    ClockKind kind_;
    uint8_t   on_;          // alarm: it will ring. Timer: it's running
    uint8_t   days_;        // alarm: 1 Monday … 64 Sunday; 0: once
    uint8_t   ringing_;     // told, not set
    int32_t   minute_;      // alarm: of the day
    int32_t   length_;      // timer: seconds
    int64_t   next_;        // told: when it rings, in seconds since 1970; 0: it won't
    int32_t   left_;        // told: timer that isn't running: seconds to go
    uint32_t  snoozed_;     // told: next_ is the end of a snooze
    char      label_[216];
};
static_assert(sizeof(ClockItem) == 248);

struct ClockAct { uint32_t id_; ClockAction action_; };

struct ClockReply {
    uint32_t ok_;
    uint32_t id_;
    uint32_t count_;
    uint32_t pad_;
    char     text_[240];    // why not
};
static_assert(sizeof(ClockReply) == 256);

struct ClockRinging {
    uint32_t  count_;       // how many ring
    uint32_t  snooze_;      // minutes a snooze takes
    ClockItem first_;
};
static_assert(sizeof(ClockRinging) == 256);

}  // namespace fbx::shared
