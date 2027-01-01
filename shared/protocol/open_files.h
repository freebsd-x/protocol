#pragma once

#include <cstddef>
#include <cstdint>

namespace fbx::shared {

// com.freebsdx.OpenFiles: the files apps have open, for "Open the apps from last time". The
// desktop keeps the list, never an app: one can't have a file opened for it by naming it, only
// those the person opened in it stay in its list. Each message comes with a shared-memory file
// of absolute paths, one on a line.
enum class OpenFilesOpcode : uint32_t {
    Now   = 0x01,   // app → service: uint32_t bytes, its open files (0 and no file: none)
    Given = 0x02,   // shell → service: uint32_t bytes; an app's identifier, then a file it's started with
    Last  = 0x03,   // shell → service: → uint32_t bytes; what was open when the last session ended, once.
                    // A line for each program: its app's identifier and its files, tabs between them
};
inline constexpr size_t kMostOpenFilesText = 64 * 1024;
inline constexpr size_t kMostOpenFiles = 40;           // of one program

}  // namespace fbx::shared
