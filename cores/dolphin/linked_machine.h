/*
 * TriforceStation - several Triforces in one program, linked as cabinets are, on a split screen.
 *
 * Dolphin is one machine to a program: its renderer, its configuration and the media board are global. So each linked
 * machine is a whole copy of the core, the same archive with other names (tools/build-dolphin.sh: dolphin_retro_* the
 * first, dolphin2_retro_* the second). The first copy is the one the app drives, and drives the others through this
 * table (retro_triforce_machine gives a copy's; retro_triforce_link hands them to the first). The machines talk to each
 * other over TCP on 127.0.0.1, as Dolphin has it (Core/Config/MainSettings.cpp, TriforceIPRedirections).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef TRIFORCE_LINKED_MACHINE_H
#define TRIFORCE_LINKED_MACHINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <libretro.h>
#include <vulkan/vulkan_core.h>

#define TRIFORCE_MOST_MACHINES 4

#ifdef __cplusplus
extern "C" {
#endif

/* what the first copy gives another before it loads the game */
struct triforce_setup
{
  const char* path;
  const char* sys_dir;
  unsigned machine;  /* 1 for the second copy */
  unsigned machines; /* how many are linked */
  unsigned scale;
  bool hidden; /* a game's server: nothing of it is seen, heard or played */
  retro_environment_t environment;
  retro_input_state_t input_state;
};

/* the first copy's Vulkan device, for the others' renderers */
struct triforce_device
{
  PFN_vkGetInstanceProcAddr get_instance_proc_addr;
  VkInstance instance;
  VkPhysicalDevice gpu;
  VkDevice device;
  VkQueue queue;
  uint32_t queue_family;
  void (*lock_queue)(void);
  void (*unlock_queue)(void);
};

struct triforce_machine
{
  bool (*load)(const struct triforce_setup* setup);
  bool (*start)(const struct triforce_device* device);
  void (*stop)(void);
  void (*read_pads)(void);
  /* a video field: let go on, then waited for (true when it ended in time) */
  void (*field_begin)(void);
  bool (*field_end)(unsigned milliseconds);
  void (*field_arrivals)(void); /* before a field of all: each gets the messages sent to it by now */
  bool (*in_checks)(void);
  /* the newest frame, if there is one since the last call; it stays the caller's until the next */
  bool (*take_frame)(VkImage* image, uint32_t* width, uint32_t* height);
  size_t (*sound)(int16_t* samples, size_t count);
  void (*account)(bool finished);
  bool (*take_fault)(uintptr_t address, void* registers);
};

RETRO_API const struct triforce_machine* retro_triforce_machine(void);
/* before the game loads: the other machines; none for a single one */
RETRO_API void retro_triforce_link(const struct triforce_machine* const* others, unsigned count);
/* or, for a cabinet that needs a server (The Key of Avalon's clients), that machine and the server's disc: it runs beside
 * the game, hidden */
RETRO_API void retro_triforce_server(const struct triforce_machine* server, const char* path);

#ifdef __cplusplus
}
#endif
#endif
