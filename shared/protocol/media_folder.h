#pragma once

// com.freebsdx.MediaFolder: one folder of the user's that a player may read. The user
// chooses it in the shell's picker; the desktop remembers it, opens it and gives the app a
// descriptor the kernel lets it read from and nothing else: no writing, and nothing outside
// the folder, links included. Settings lists them and takes them back.
// Code, our code editor, may have one too: that one it also writes in, and what it builds
// and runs starts there (com.freebsdx.Terminal).

#include <cstdint>

namespace fbx::shared {

enum class MediaFolderOpcode : uint32_t {
    Open    = 0x01,  // app: the one it has, if any       → MediaFolderReply (+ descriptor)
    Choose  = 0x02,  // app: the user picks one            → MediaFolderReply (+ descriptor)
    Forget  = 0x03,  // app: gives its own back            → MediaFolderReply
    List    = 0x04,  // Settings: uint32_t which           → MediaFolderEntry
    Revoke  = 0x05,  // Settings: MediaFolderEntry.app_    → MediaFolderReply
    Revoked = 0x06,  // the desktop → that app: it has no folder any more
};

enum class MediaFolderState : uint32_t {
    None      = 0,   // none chosen (or given back)
    Given     = 1,   // with the descriptor; folder_ says which, to show
    Cancelled = 2,   // the user chose nothing: as it was
    Failed    = 3,   // folder_ says why, in words
};

struct MediaFolderReply {
    uint32_t state_;         // MediaFolderState
    char     folder_[252];
};
static_assert(sizeof(MediaFolderReply) == 256);

struct MediaFolderEntry {
    uint32_t index_, count_;   // count_: how many there are
    char     app_[24];         // its executable's name
    char     folder_[224];
};
static_assert(sizeof(MediaFolderEntry) == 256);

}  // namespace fbx::shared
