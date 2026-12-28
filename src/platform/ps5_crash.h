/*
 * SwanStationPS5 - crash reports into SwanStationPS5.log (PS5 only; no-ops elsewhere).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef SwanStationPS5_PS5_CRASH_H
#define SwanStationPS5_PS5_CRASH_H

#include <stddef.h>

#if defined(__PROSPERO__)
void ps5_crash_install(const char *log_path);
/* Names the step in progress; a crash report says which one it was. */
void ps5_crash_step(const char *step);
/* A core's own words for a report: which of its memory `address` is in ("" for none), and what it was doing */
typedef void (*ps5_crash_describe_t)(const void *address, char *place, size_t place_size, char *doing, size_t doing_size);
void ps5_crash_describe(ps5_crash_describe_t describe);
#else
#define ps5_crash_install(path) ((void)(path))
#define ps5_crash_step(step) ((void)(step))
#endif

#endif
