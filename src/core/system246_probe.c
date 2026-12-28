/*
 * SystemStation: the console memory test of PCSX2X6's needs (cores/pcsx2x6/probe/pcsx2x6_probe.c), run once inside the
 * app itself, whose memory comes from a big app's budget rather than a payload's: its report in
 * /data/SystemStation/pcsx2x6-probe-app.log. Only while PCSX2X6 is being ported (docs/SYSTEM246.md).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../SwanStationPS5.h"
#if defined(STATION_SYSTEM246) && defined(__PROSPERO__)
#define PCSX2X6_PROBE_IN_APP 1
#include "../../cores/pcsx2x6/probe/pcsx2x6_probe.c"
#endif
