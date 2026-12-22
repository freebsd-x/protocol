#pragma once

// The icon for an audio device, by what it is (AudioDevicePage::kind_): Settings'
// Output Device and Microphone lists and the quick panel's output picker show it
// before the device's name.

#include <cstdint>

#include "shared/icons.h"
#include "shared/protocol/audio.h"

namespace fbx::shared {

inline const char* audioDeviceIcon(uint32_t kind) {
    switch (static_cast<AudioDeviceKind>(kind)) {
    case AudioDeviceKind::Headphones:
    case AudioDeviceKind::Bluetooth:  return ICON_HEADPHONES;
    case AudioDeviceKind::LineOut:    return ICON_PLUG;
    case AudioDeviceKind::Hdmi:       return ICON_MONITOR;
    case AudioDeviceKind::Digital:    return ICON_LINK;
    case AudioDeviceKind::Microphone: return ICON_MIC;
    case AudioDeviceKind::Speakers:
    case AudioDeviceKind::Unknown:    break;
    }
    return ICON_VOLUME;
}

}  // namespace fbx::shared
