#pragma once
// com.freebsdx.LocalAi: the AI that runs on this computer (llama.cpp and a model), set up,
// started and removed by the desktop. The Assistant's alone. Setting it up is asked of the
// person by the desktop itself, each time: the request waits for the answer.
// (Included by shared/protocol.h.)

#include <cstdint>

namespace fbx::shared {

enum class LocalAiOpcode : uint32_t {
    GetState = 0x01,   // → LocalAiState
    SetUp    = 0x02,   // LocalAiAsk → LocalAiState, once it's begun (or was declined)
    Stop     = 0x03,   // the download: gone on with by the next SetUp → LocalAiState
    Start    = 0x04,   // now, not only at the next sign-in → LocalAiState
    Remove   = 0x05,   // LocalAiAsk → LocalAiState
};

enum class LocalAiIs : uint32_t {
    Absent = 0, Fetching = 1, Checking = 2, Stopped = 3, Starting = 4, Ready = 5, Failed = 6,
};

struct LocalAiAsk {
    uint32_t speech_;        // the speech model too
};

struct LocalAiState {
    uint32_t is_;            // LocalAiIs
    uint32_t program_;       // llama-server is on this computer
    uint32_t speech_;        // the speech model is here
    uint32_t declined_;      // (SetUp) the person said no
    uint64_t done_, all_;    // bytes, while fetching
    uint64_t model_bytes_, speech_bytes_;   // how much each is
    char     why_[192];      // English, for the person (Failed)
};
static_assert(sizeof(LocalAiState) == 240);

// In AppSandboxConsentRequest::permission_: not a permission that's kept, but a question
// about this one time. (Capabilities are small numbers: permission_store.h.)
inline constexpr uint32_t kConsentLocalAi = 100;

}  // namespace fbx::shared
