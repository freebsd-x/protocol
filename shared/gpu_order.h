#pragma once

#include <cstddef>
#include <cstdlib>
#if defined(__FreeBSD__)
#include <sys/types.h>
#include <sys/sysctl.h>
#endif

namespace fbx::shared {

// Does the GPU do all programs' work in the order they asked for it (as xdrm_intel
// says it does)? Then a picture may be passed on while it's still being drawn: whoever
// draws with it is only asking for that after. Other drivers promise that only for
// what one program asks. (FBX_GPU_IN_ORDER=0 or 1 says so instead.)
[[nodiscard]] inline bool gpuKeepsOrder() noexcept {
    if (const char* said = std::getenv("FBX_GPU_IN_ORDER"); said && *said) return *said == '1';
#if defined(__FreeBSD__)
    int yes = 0;
    std::size_t size = sizeof yes;
    return sysctlbyname("dev.drmn.0.in_order", &yes, &size, nullptr, 0) == 0 && size == sizeof yes && yes == 1;
#else
    return false;
#endif
}

} // namespace fbx::shared
