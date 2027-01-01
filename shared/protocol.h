#pragma once

// The wire protocol between the compositor, the shell and apps: the core
// records (surfaces, input, XBus) and every XBus service's opcodes and
// payloads. It was one 7,207-line header; the parts are in shared/protocol/
// by domain (review #10). Include this, or just the part you need.

#include "shared/protocol/core.h"
#include "shared/protocol/audio.h"
#include "shared/protocol/input.h"
#include "shared/protocol/power.h"
#include "shared/protocol/display.h"
#include "shared/protocol/network.h"
#include "shared/protocol/security.h"
#include "shared/protocol/desktop.h"
#include "shared/protocol/apps.h"
#include "shared/protocol/app_settings.h"
#include "shared/protocol/clock.h"
#include "shared/protocol/files.h"
#include "shared/protocol/local_ai.h"
#include "shared/protocol/media_folder.h"
#include "shared/protocol/open_files.h"
#include "shared/protocol/sticks.h"
#include "shared/protocol/system.h"
