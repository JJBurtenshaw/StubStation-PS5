// SystemStation - see GSDeviceMemory.cpp
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "common/Pcsx2Defs.h"

#include <memory>

class GSDevice;

std::unique_ptr<GSDevice> MakeGSDeviceMemory();

/// Given each finished frame, on the GS thread (pcsx2x6_libretro.cpp): RGBA pixels, pitch in pixels. No pixels when the
/// PS2 shows no picture.
void GSDeviceMemoryPresent(const u32* pixels, int width, int height, int pitch);
