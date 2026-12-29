#pragma once

#include <cstdint>

namespace fbx::shared {

// ── Files — com.freebsdx.Files ────────────────────────────────────────────────
// What the Files app does to files, outside its sandbox (xserver/file_ops.h has the
// rules). That app alone may ask; Archive, for what's about archives. Paths are as long as they are, so what's asked for
// comes as text in anonymous shared memory, each piece ended by a NUL, and so do lists.
// Every request gets a FilesReply; a job then tells how it goes in FilesEvents, sent
// to its window unasked (transaction 0).

enum class FilesOpcode : uint32_t {
    List      = 0x01,   // FilesList; [folder] → fd: FilesEntry records (count_ of them)
    ListTrash = 0x02,   // nothing → the same, the latest first
    Places    = 0x03,   // nothing → fd: for each drive its name, its path, "1" if it can be changed
    Rename    = 0x04,   // [item, new name]
    NewFolder = 0x05,   // [parent, name] → text_: the name it got
    Start     = 0x06,   // FilesJob; [folder to (copy, move), item, item…] → job_
    Answer    = 0x07,   // FilesAnswer: to a Question
    Cancel    = 0x08,   // FilesAnswer (job_): stop. Its Done still comes
    Hold      = 0x09,   // FilesJob (copy or move); [item…]: to be pasted, in any Files window
    Held      = 0x0a,   // nothing → fd: [item…]; job_: the verb, 0 if nothing's held
    ArchiveList = 0x0b, // [archive, password] → fd: FilesEntry records, each name its path in the archive
    NewFile   = 0x0c,   // [parent, name] → text_: the name it got (an empty file; #39)
    Picture   = 0x0d,   // [a PNG or JPEG] → fd: what's in it, for the desktop's icons (#39) to
                        // make a small picture of. (Read here, decoded there, in its sandbox:
                        // never in the compositor.)
    Drag      = 0x0e,   // FilesDrag; [item…]: what a window starts dragging, for the one it's
                        // dropped on (the desktop and Files windows are other processes)
    Dragged   = 0x0f,   // [the dropped path] → fd: [item…] if that's the first of what's being
                        // dragged (and it started within a minute); job_ 1 if it may be moved
    Event     = 0x10,   // → the app
    Fetch     = 0x11,   // [a file on a phone, camera or share] → fd: [the path of a copy of it here, to open]
    // Folders other computers share (SMB). Kept in a list: which, and for whom, never the password.
    Shares    = 0x12,   // nothing → fd: for each its name, its path ("" if it isn't open), computer, folder, user, "1" if its password is kept
    ShareOpen = 0x13,   // [computer, folder, user, password] → text_: its path. It's in the list from then on
                        //   … and two more: "keep" (its password, in the keychain) or "kept" (the one that is) or "",
                        //   and the keychain's own password, once one of kShareKeychain… was the answer
                        //   … and one more: the address it was found at (Nearby), or ""
    ShareClose  = 0x14, // [its path]
    ShareForget = 0x15, // [computer, folder]: closed, and out of the list; with "password": only its kept password
    Nearby      = 0x17, // ["bonjour"] or ["windows"]: the computers nearby that share folders, looked for now, in two
                        //   to six seconds → fd: for each the name to show, the one to open it by, its address;
                        //   job_ 1: none were found, and the firewall is on
    ShareFolders = 0x18, // [computer, user, password, the address it was found at or ""] → fd: the name of each folder it
                        //   shares; text_: the address it answered at, if its name couldn't be looked up
    ShareHelper = 0x16, // ["install"]: gets what opens them, the package freebsd-x-shares; ["wait"]: how that goes,
                        //   once it's done or in a second or two → error_: 0 it's here, EINPROGRESS, ENOENT it isn't,
                        //   ECANCELED it couldn't be got (text_: why)
};

// What ShareOpen answers besides an errno.
inline constexpr int32_t kShareKeychainNew    = 1001;   // the keychain has no password yet: the one given next is its own
inline constexpr int32_t kShareKeychainLocked = 1002;
inline constexpr int32_t kShareKeychainWrong  = 1003;
inline constexpr int32_t kShareNotKept        = 1004;
inline constexpr int32_t kShareMoved          = 1005;   // it isn't sure that it's the one at this address (text_): asked before a password goes there

// Undo: the last rename, new folder, copy, move or move to the Trash of the same window.
// What was copied goes to the Trash; what has changed since, or whose old place is taken,
// stays as it is and can be tried again. Putting back and emptying the Trash can't be
// undone, and what was done before them can't either then.
//
// Empty: [what's to go…] as ListTrash gave it; without any, all that's there.
// Pack: [archive to make, item, item…]. Unpack: [archive, folder to, password, wanted…], all
// of it without any wanted; more than one thing goes in a folder named after the archive.
// Erase: deleted for good, not to the Trash (Shift+Delete); can't be undone.
enum class FilesVerb : uint32_t { Copy = 1, Move = 2, Trash = 3, Restore = 4, Empty = 5, Undo = 6, Pack = 7, Unpack = 8, Erase = 9 };

struct FilesList { uint32_t hidden_; };
struct FilesDrag { uint32_t changeable_; };   // 0: from a snapshot (copied, never moved)      // 1: also what starts with a dot

struct FilesJob { FilesVerb verb_; };
struct FilesAnswer {
    uint32_t job_;
    uint32_t choice_;        // 1 replace (the old one goes to the Trash), 2 keep both, 3 skip, 4 stop
    uint32_t for_all_;       // and the same for the rest
};

struct FilesReply {
    int32_t  error_;         // 0 or an errno; then text_ says it in words
    uint32_t count_;
    uint32_t job_;
    uint32_t pad_;
    char     text_[240];
};
static_assert(sizeof(FilesReply) == 256);

// In a list: this, then the name, its path and where it was, each ended by a NUL (the
// last two empty but in the Trash).
struct FilesEntry {
    int64_t  size_;
    int64_t  mtime_;
    uint8_t  kind_;          // 0 file, 1 folder, 2 something else
    uint8_t  link_;
    uint8_t  locked_;        // in an archive: needs its password
    uint8_t  pad_[5];
};
static_assert(sizeof(FilesEntry) == 24);

enum class FilesEventKind : uint32_t { Progress = 1, Question = 2, Done = 3 };
struct FilesEvent {
    uint32_t       job_;
    FilesEventKind kind_;
    uint64_t       bytes_, total_;
    uint32_t       item_, items_;
    uint32_t       folder_;      // Question: the one in the way is a folder. Done: there's something to undo
    uint32_t       failed_;      // Done: how many couldn't be
    int32_t        error_;       // Done: the first one's errno. Unpack: ENEEDAUTH and EAUTH are about the password
    char           text_[212];   // Progress, Question: the item's name; Done: what came of it
};
static_assert(sizeof(FilesEvent) == 256);

}  // namespace fbx::shared
