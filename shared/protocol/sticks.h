#pragma once

// com.freebsdx.Sticks: USB sticks, memory cards, phones (MTP) and cameras (PTP). The desktop
// sees one plugged in and tells the shell; it's opened (mounted) when the user says so, and
// ejected before it's taken out. For the shell, Files and Disk Manager.

#include <cstdint>

namespace fbx::shared {

enum class StickOpcode : uint32_t {
    List    = 0x01,  // uint32_t which                      → StickPage
    Open    = 0x02,  // StickName: a volume                 → StickReply, path_: where it is now
    Eject   = 0x03,  // StickName: the stick that's on      → StickReply, text_: what to tell the user
    Changed = 0x04,  // the desktop → everyone: ask again
    Event   = 0x05,  // the desktop → the shell: StickEvent
};

enum class StickKind : uint32_t { Stick = 0, Card = 1, Phone = 2, Camera = 3 };

struct StickInfo {
    char     dev_[20];        // "da0s1"
    char     name_[64];       // what it's called, or its size and kind
    char     path_[104];      // where it's open; empty: it isn't
    uint64_t bytes_, free_;   // free_: only while it's open
    uint32_t kind_;           // StickKind: a USB stick, a memory card, a phone or a camera
    uint32_t unreadable_;     // tried, and nothing here can read it
};
static_assert(sizeof(StickInfo) == 216);

struct StickPage {
    uint32_t  index_, count_;
    StickInfo stick_;
    char      type_[16];      // what it's formatted as: a key of file_systems.h; empty: not known
    uint8_t   pad_[16];
};
static_assert(sizeof(StickPage) == 256);

struct StickName { char dev_[20]; uint8_t pad_[236]; };
static_assert(sizeof(StickName) == 256);

struct StickReply {
    uint32_t ok_;
    char     path_[104];
    char     text_[148];      // in words: why not, or that it can be taken out
};
static_assert(sizeof(StickReply) == 256);

enum class StickEventKind : uint32_t {
    Came   = 1,   // plugged in; not looked into
    Opened = 2,   // plugged in, and opened as Settings says
    Failed = 3,   // …but it couldn't be: text_
    Lost   = 4,   // taken out while it was open
};

struct StickEvent {
    StickEventKind kind_;
    uint32_t       volumes_;  // how many the stick has; stick_ is the biggest
    StickInfo      stick_;
    char           text_[32];
};
static_assert(sizeof(StickEvent) == 256);

}  // namespace fbx::shared
