/*
 * TriforceStation - Dolphin's Triforce emulation as a libretro core, for the PS5 (tools/build-dolphin.sh puts it in
 * build/dolphin-ps5/libdolphin.a with Dolphin, its functions renamed dolphin_retro_*; src/core/host.c drives it).
 *
 * The game: a disc image Dolphin reads (.iso, .gcm, .rvz, .ciso, .gcz...) or a MAME set, the zip that holds its
 * security PIC with the GD-ROM's CHD in a folder of the set's name (Dolphin's DiscIO/TriforceGDBlob.cpp, ours).
 * Dolphin sees a Triforce disc by its boot.id and fits the board's own hardware by itself: the media board, the
 * baseboard, the JVS I/O board, the card readers.
 *
 * The picture: Dolphin's Vulkan renderer on a device made on the host's instance and GPU, as the host asks for it
 * through the negotiation interface (create_device); each finished frame is an image of a small ring, handed over
 * with set_image. Dolphin submits from threads of its own to the one queue, under the host's lock (lock_queue).
 * The pace: the host's. Dolphin's own speed limit is off; its CPU thread stops at the end of each video field until
 * the next retro_run lets it go on (Gate), so the game stands still when the host asks for no frames (the menu).
 * The sound: taken from Dolphin's mixer, a field's worth each retro_run.
 * The controls: GameCube pads as Dolphin's I/O board reads them, each game's own controls on the PS5 buttons its
 * Buttons page gives them. Select is a coin; the cabinet's Test and Service are L3 and R3 as the host sends them
 * (src/main.c, arcade_cabinet_buttons: never from a stick).
 *
 * Linked machines (linked_machine.h): this file is each of them. The first, which the app drives, runs the others a field
 * at a time beside its own, puts the pictures side by side and mixes the sounds.
 *
 * The GPU device stays the screen's after the game ends, so a game starts once in a process: closing it restarts the
 * app (src/main.c).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "VideoBackends/Vulkan/VulkanHost.h"

#include <pthread.h>
#include <signal.h>
#include <ucontext.h>

#include <libretro.h>
#include <libretro_vulkan.h>

#include "linked_machine.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "AudioCommon/Mixer.h"
#include "AudioCommon/SoundStream.h"
#include "Common/CommonPaths.h"
#include "Common/Config/Config.h"
#include "Common/FileUtil.h"
#include "Common/Logging/LogManager.h"
#include "Common/MsgHandler.h"
#include "Common/WindowSystemInfo.h"
#include "Core/Boot/Boot.h"
#include "Core/BootManager.h"
#include "Core/Config/GraphicsSettings.h"
#include "Core/Config/MainSettings.h"
#include "Core/ConfigManager.h"
#include "Core/Core.h"
#include "Core/HW/DVD/AMMediaboard.h"
#include "Core/HW/GCPad.h"
#include "Core/HW/Memmap.h"
#include "Core/HW/ProcessorInterface.h"
#include "Core/HW/Triforce/FZeroAX.h"
#include "Core/HW/Triforce/MarioKartGP.h"
#include "Core/HW/Triforce/Touchscreen.h"
#include "Core/HW/Triforce/WheelForce.h"
#include "Core/HW/VideoInterface.h"
#include "Core/Host.h"
#include "Core/MemTools.h"
#include "Core/PowerPC/PowerPC.h"
#include "Core/State.h"
#include "Core/System.h"
#include "DiscIO/TriforceGDBlob.h"
#include "InputCommon/GCPadStatus.h"
#include "UICommon/UICommon.h"
#include "VideoCommon/Statistics.h"
#include "VideoCommon/VideoBackendBase.h"
#include "VideoCommon/VideoConfig.h"
#include "VideoCommon/VideoEvents.h"

#ifndef DOLPHIN_DATA_ROOT
#define DOLPHIN_DATA_ROOT "/data/TriforceStation"
#endif
#ifndef DOLPHIN_SYS_DIR
#define DOLPHIN_SYS_DIR "/app0/assets/dolphin-sys"
#endif

/* the app's steering wheel (src/platform/ps5_wheel_game.c) */
extern "C" bool plat_wheel_read(int* steer, int* gas, int* brake);
extern "C" const char* game_folder(int index); /* the folders the app looks for games in (src/main.c); null past the last */
extern "C" void plat_wheel_force(bool on, int spring, int center, int damper, int push, int shake,
                                 int shake_period);
extern "C" void plat_wheel_force_most(int spring, int damper);

namespace
{
using Clock = std::chrono::steady_clock;

constexpr double FIELD_RATE = 60.0 / 1.001;
constexpr u32 SAMPLE_RATE = 48000;
constexpr int PLAYERS = 2;

retro_environment_t environ_cb;
retro_video_refresh_t video_cb;
retro_audio_sample_batch_t audio_batch_cb;
retro_input_poll_t input_poll_cb;
retro_input_state_t input_state_cb;
retro_log_printf_t log_cb;
retro_set_rumble_state_t rumble_cb; // null: the host has none

const retro_hw_render_interface_vulkan* vk;
std::unique_ptr<BootParameters> g_boot;  // the game, until the host's device is there
bool g_ui_common_up;
bool g_booted; // a game has gone on to its start: the process is for it alone
std::atomic<bool> g_started;   // BootCore went well
std::atomic<bool> g_picture;   // the game's first picture came
std::atomic<bool> g_failed;
Clock::time_point g_boot_time;
unsigned g_shown;                // frames the host was given, and the sound's peak, since the last account()
int g_loudest;
std::atomic<unsigned> g_draws;   // the last frame's draw calls
u32 g_scale = 2;
std::string g_sys_dir = DOLPHIN_SYS_DIR; // Dolphin's own data (Data/Sys)

/* linked machines: this one's place (0: the first, the one the app drives) and how many there are (1: not linked) */
unsigned g_machine;
unsigned g_machines = 1;
std::array<const triforce_machine*, TRIFORCE_MOST_MACHINES - 1> g_others{}; /* the first's: the rest of them */
/* The Key of Avalon: a player's cabinet (a client) and the server it asks for, two machines and one player */
std::string g_server_path; /* the first's: the second is its server, from this disc */
bool g_hidden;             /* this one is the server: unseen, unheard, and nobody plays it */

/* cabinets on a split screen, each its player's */
bool split()
{
  return g_machines > 1 && !g_hidden && g_server_path.empty();
}

std::span<const triforce_machine* const> others()
{
  return {g_others.data(), g_machine == 0 ? g_machines - 1 : 0};
}

void say(const char* fmt, ...)
{
  char line[1024];
  va_list args;
  va_start(args, fmt);
  vsnprintf(line, sizeof(line), fmt, args);
  va_end(args);
  char name[24] = "dolphin";
  if (g_hidden)
    snprintf(name, sizeof(name), "dolphin, server");
  else if (split())
    snprintf(name, sizeof(name), "dolphin, player %u", g_machine + 1);
  if (log_cb)
    log_cb(RETRO_LOG_INFO, "%s: %s\n", name, line);
  else
    fprintf(stderr, "%s: %s\n", name, line);
}

void show_message(const char* text, unsigned frames = 480)
{
  retro_message message = {text, frames};
  environ_cb(RETRO_ENVIRONMENT_SET_MESSAGE, &message);
}

Core::System& system_()
{
  return Core::System::GetInstance();
}

bool is_running()
{
  return g_started && Core::IsRunning(system_());
}

/* A state asked for as the game starts (Quick resume): Dolphin's threads take a moment to come up */
bool wait_running()
{
  for (int i = 0; i < 2000 && g_started && !Core::IsRunning(system_()) &&
                  !Core::IsUninitialized(system_());
       ++i)
  {
    Core::HostDispatchJobs(system_());
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  return is_running();
}

/* ---------------------------------------------------------------- the pace */

/* The CPU thread waits here at the end of each field (field_end), until the host has asked for the next (run_field) */
class Gate
{
public:
  void field_end()
  {
    std::unique_lock lock(m_mutex);
    const auto took = std::chrono::duration<double, std::milli>(Clock::now() - m_resumed).count();
    m_took += took;
    m_longest = std::max(m_longest, took);
    ++m_fields;
    m_allowed = false;
    m_changed.notify_all();
    m_changed.wait(lock, [this] { return m_allowed || m_open > 0; });
    m_resumed = Clock::now();
  }

  /* How long the fields took the CPU thread since the last call, all together and the longest, in milliseconds */
  std::pair<double, double> take_times()
  {
    const std::lock_guard lock(m_mutex);
    return {std::exchange(m_took, 0.0), std::exchange(m_longest, 0.0)};
  }

  /* One more field: true when it finished in time. A field that takes longer goes on by itself, and the next call
   * waits for that one. */
  u64 fields()
  {
    const std::lock_guard lock(m_mutex);
    return m_fields;
  }

  void begin_field()
  {
    const std::lock_guard lock(m_mutex);
    m_allowed = true;
    m_changed.notify_all();
  }

  bool end_field(std::chrono::milliseconds most)
  {
    std::unique_lock lock(m_mutex);
    const u64 before = m_seen;
    const auto ended = [&] { return m_fields != before || !m_allowed; };
    const bool finished = m_changed.wait_for(lock, most, ended);
    m_seen = m_fields;
    return finished;
  }

  /* Open: the CPU thread never waits (a state, the game's end: other threads wait for it to stop somewhere else) */
  void open()
  {
    const std::lock_guard lock(m_mutex);
    ++m_open;
    m_changed.notify_all();
  }
  void close()
  {
    const std::lock_guard lock(m_mutex);
    --m_open;
  }

private:
  std::mutex m_mutex;
  std::condition_variable m_changed;
  u64 m_fields = 0;
  u64 m_seen = 0;
  Clock::time_point m_resumed = Clock::now();
  double m_took = 0.0;
  double m_longest = 0.0;
  int m_open = 0;
  bool m_allowed = false;
};

Gate g_gate;
Common::EventHook g_field_hook;
Common::EventHook g_frame_hook;

struct GateOpen
{
  GateOpen() { g_gate.open(); }
  ~GateOpen() { g_gate.close(); }
  GateOpen(const GateOpen&) = delete;
  GateOpen& operator=(const GateOpen&) = delete;
};

/* ---------------------------------------------------------------- Dolphin's log and alerts */

class HostLog final : public Common::Log::LogListener
{
public:
  void Log(Common::Log::LogLevel level, const char* msg) override
  {
    if (!log_cb)
      return;
    const retro_log_level to = level == Common::Log::LogLevel::LERROR   ? RETRO_LOG_ERROR :
                               level == Common::Log::LogLevel::LWARNING ? RETRO_LOG_WARN :
                                                                          RETRO_LOG_INFO;
    std::string_view line(msg);
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
      line.remove_suffix(1);
    log_cb(to, "%.*s\n", static_cast<int>(line.size()), line.data());
  }
};

/* No dialogs here: an alert goes in the log, and the answer to a question is yes (go on) */
bool on_alert(const char* caption, const char* text, bool yes_no, Common::MsgType style)
{
  say("%s: %s", caption, text);
  return true;
}

/* ---------------------------------------------------------------- the game's buttons (the game menu's Buttons) */

/* The PS5's buttons a control can be on, in the game menu's order (src/embed.h, EMBED_PAD_BUTTONS): Cross, Circle,
 * Square, Triangle, L1, R1, L2, R2, None */
constexpr std::array<unsigned, 8> PAD_IDS = {
    RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_Y,
    RETRO_DEVICE_ID_JOYPAD_X, RETRO_DEVICE_ID_JOYPAD_L, RETRO_DEVICE_ID_JOYPAD_R,
    RETRO_DEVICE_ID_JOYPAD_L2, RETRO_DEVICE_ID_JOYPAD_R2};
enum PadButtonIndex
{
  CROSS,
  CIRCLE,
  SQUARE,
  TRIANGLE,
  L1,
  R1,
  L2,
  R2,
  NONE
};

/* What a control is on the GameCube pad that Dolphin's I/O board reads (Core/HW/Triforce): a button, or a trigger */
constexpr u32 GAS = 0x10000;   // the right trigger, as far as it is pressed
constexpr u32 BRAKE = 0x20000; // the left one

struct Control
{
  const char* name;
  u32 gc;
  int pad;  // the PS5 button at first
};

constexpr Control F_ZERO[] = {{"Accelerate", GAS, R2},
                              {"Brake", BRAKE, L2},
                              {"Boost", PAD_BUTTON_A, CROSS},
                              {"Left paddle", PAD_BUTTON_X, L1},
                              {"Right paddle", PAD_BUTTON_Y, R1}};
constexpr Control MARIO_KART[] = {{"Accelerate", GAS, R2},
                                  {"Brake", BRAKE, L2},
                                  {"Item", PAD_BUTTON_A, CROSS},
                                  {"Cancel", PAD_BUTTON_B, CIRCLE}};
constexpr Control STRIKER_2002[] = {{"Short pass", PAD_BUTTON_A, CROSS},
                                    {"Long pass", PAD_BUTTON_X, CIRCLE},
                                    {"Shoot", PAD_BUTTON_B, SQUARE}};
constexpr Control STRIKER_4[] = {{"Short pass", PAD_BUTTON_A, CROSS},
                                 {"Long pass", PAD_BUTTON_X, CIRCLE},
                                 {"Shoot", PAD_BUTTON_B, SQUARE},
                                 {"Dash", PAD_BUTTON_Y, R1}};
constexpr Control BASEBALL[] = {{"Button A", PAD_BUTTON_B, CROSS},
                                {"Button B", PAD_BUTTON_A, CIRCLE},
                                {"Gekitou", PAD_TRIGGER_L, SQUARE}};
constexpr Control AVALON[] = {{"Touch the screen", GAS, CROSS},
                              {"Switch 1", PAD_BUTTON_A, SQUARE},
                              {"Switch 2", PAD_BUTTON_B, TRIANGLE}};

constexpr std::size_t MOST_CONTROLS = 5;
std::span<const Control> g_controls;
std::array<int, MOST_CONTROLS> g_map{};
std::string g_map_file;
bool g_drives;        // a steering wheel and pedals
bool g_touches;       // a touchscreen
bool g_stick_is_dpad; // the cabinet has a digital lever

void buttons_defaults()
{
  for (std::size_t i = 0; i < g_controls.size(); ++i)
    g_map[i] = g_controls[i].pad;
}

void buttons_save()
{
  FILE* const f = fopen(g_map_file.c_str(), "w");
  if (!f)
    return;
  for (std::size_t i = 0; i < g_controls.size(); ++i)
    fprintf(f, "%zu=%d\n", i, g_map[i]);
  fclose(f);
}

/* The booted game's controls, and the player's choices for them */
void buttons_load()
{
  switch (AMMediaboard::GetGameType())
  {
  case AMMediaboard::FZeroAX:
  case AMMediaboard::FZeroAXMonster:
    g_controls = F_ZERO;
    g_drives = true;
    break;
  case AMMediaboard::MarioKartGP:
  case AMMediaboard::MarioKartGP2:
    g_controls = MARIO_KART;
    g_drives = true;
    break;
  case AMMediaboard::VirtuaStriker4:
  case AMMediaboard::VirtuaStriker4_2006:
    g_controls = STRIKER_4;
    break;
  case AMMediaboard::GekitouProYakyuu:
    g_controls = BASEBALL;
    g_stick_is_dpad = true;
    break;
  case AMMediaboard::KeyOfAvalon:
    g_controls = AVALON;
    g_touches = true;
    /* Its text is drawn from sheets of letters that it rewrites in place, one letter at a time. Dolphin tells a changed
     * texture by 128 samples of it, which miss a letter: the old one stayed (I0SERT NORE COI0). 0: all of it. */
    Config::SetBase(Config::GFX_SAFE_TEXTURE_CACHE_COLOR_SAMPLES, 0);
    break;
  default:
    g_controls = STRIKER_2002;
    g_stick_is_dpad = true;
    break;
  }
  buttons_defaults();

  const std::string folder = DOLPHIN_DATA_ROOT "/buttons/";
  File::CreateFullPath(folder);
  g_map_file = folder + SConfig::GetInstance().GetGameID() + ".ini";
  if (FILE* const f = fopen(g_map_file.c_str(), "r"))
  {
    unsigned index;
    int pad;
    while (fscanf(f, "%u=%d", &index, &pad) == 2)
    {
      if (index < g_controls.size() && pad >= 0 && pad <= NONE)
        g_map[index] = pad;
    }
    fclose(f);
  }
}

/* ---------------------------------------------------------------- the pads */

std::mutex g_pads_mutex;
std::array<GCPadStatus, PLAYERS> g_pads = [] {
  std::array<GCPadStatus, PLAYERS> pads{};
  for (GCPadStatus& pad : pads)
    pad.stickX = pad.stickY = pad.substickX = pad.substickY = 0x80;
  return pads;
}();
std::atomic<int> g_levers = -1; // a first start to be adjusted: its fields so far; -1: not that, or over
int g_levers_from; // the field its adjustment is done from

/* The first start of a Virtua Striker 4 waits at a screen for both players' levers to be moved all the way and then
 * Start, and one player has no second lever: this does it, some 17 seconds in. (Virtua Striker 4 is at that screen from
 * 10 seconds in or less, by a console's log, until Start. Virtua Striker 2002 and Gekitou Pro Yakyuu have digital levers:
 * nothing to adjust.) F-Zero AX and its Monster Ride wait the same way for their wheel and pedals, once the wheel's motor
 * is checked, some 2,450 to 2,680 fields in: LEVERS_FROM_F_ZERO is counted with that check as 2,450 (adjustment_field). */
constexpr int LEVERS_FROM_STRIKER = 1040;
constexpr int LEVERS_FROM_F_ZERO = 2600;
constexpr int F_ZERO_WHEEL_CHECKED = 2450;
constexpr int LEVERS_STEP = 80; /* of fields: half of them held, half let go */
constexpr int LEVERS_STEPS = 6; /* the four ways, the pedals, Start */

GCPadStatus levers_moved(int field)
{
  GCPadStatus pad{};
  pad.stickX = pad.stickY = pad.substickX = pad.substickY = 0x80;
  if ((field - g_levers_from) % LEVERS_STEP >= LEVERS_STEP / 2)
    return pad;
  switch ((field - g_levers_from) / LEVERS_STEP)
  {
  case 0:
    pad.stickY = 0; /* down */
    break;
  case 1:
    pad.stickY = 0xff;
    break;
  case 2:
    pad.stickX = 0;
    break;
  case 3:
    pad.stickX = 0xff;
    break;
  case 4:
    if (g_drives)
      pad.triggerLeft = pad.triggerRight = 0xff;
    break;
  case 5:
    pad.button = PAD_BUTTON_START;
    break;
  }
  return pad;
}

/* On Dolphin's CPU thread, as the I/O board is read */
GCPadStatus pad_status(int port)
{
  if (port < 0 || port >= PLAYERS || (port > 0 && g_machines > 1))
    return {};
  if (const int field = g_levers; field >= g_levers_from)
    return levers_moved(field);
  const std::lock_guard lock(g_pads_mutex);
  return g_pads[port];
}

bool pressed(unsigned port, unsigned id)
{
  return input_state_cb(port + g_machine, RETRO_DEVICE_JOYPAD, 0, id) != 0;
}

int stick(unsigned port, unsigned index, unsigned id)
{
  return input_state_cb(port + g_machine, RETRO_DEVICE_ANALOG, index, id);
}

/* How far a PS5 button is down, 0 to 255: the triggers' travel, the others all or nothing */
u8 pad_value(unsigned port, int pad)
{
  if (pad < 0 || pad >= NONE)
    return 0;
  const unsigned id = PAD_IDS[pad];
  if (pad == L2 || pad == R2)
  {
    const int travel =
        input_state_cb(port + g_machine, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_BUTTON, id);
    if (travel > 0)
      return static_cast<u8>(travel >> 7);
  }
  return pressed(port, id) ? 0xff : 0;
}

/* libretro's -32768..32767 on the pad's 0..255 */
u8 axis(int value)
{
  return static_cast<u8>(std::clamp((value + 32768) >> 8, 0, 255));
}

/* The Key of Avalon's touchscreen: the game draws a pointer where it was last touched. The left stick (or the D-pad, a
 * little at a time) moves it, and the button touches there. */
void touch(int x, int y, GCPadStatus* pad)
{
  static float at_x = 320.0f, at_y = 240.0f;
  constexpr float MOST = 11.0f; /* pixels of the game's 640 in a field, the stick held over */
  constexpr float DEAD = 0.12f;
  const auto speed = [](int value) {
    const float part = std::clamp(static_cast<float>(value) / 32767.0f, -1.0f, 1.0f);
    const float over = std::max(std::abs(part) - DEAD, 0.0f) / (1.0f - DEAD);
    return std::copysign(over * over * MOST, part);
  };
  const auto nudge = [pad](u16 less, u16 more) {
    return ((pad->button & more) ? 2.0f : 0.0f) - ((pad->button & less) ? 2.0f : 0.0f);
  };
  at_x = std::clamp(at_x + speed(x) + nudge(PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT), 4.0f, 636.0f);
  at_y = std::clamp(at_y + speed(y) + nudge(PAD_BUTTON_UP, PAD_BUTTON_DOWN), 4.0f, 476.0f);
  Triforce::SetHostTouch(at_x, at_y, pad->triggerRight >= 0x40);
  /* (Start is the I/O board's "Debug On" switch) */
  pad->button &= static_cast<u16>(~PAD_BUTTON_START);
}

/* (a linked machine's one player is its own controller, port + g_machine; the wheel is the first's) */
void read_pads()
{
  if (g_hidden)
    return; /* (pads at rest, as they started) */
  std::array<GCPadStatus, PLAYERS> pads{};
  bool coin = false;
  for (unsigned p = 0; p < (g_machines > 1 ? 1 : PLAYERS); ++p)
  {
    GCPadStatus& s = pads[p];
    int x = stick(p, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X);
    const int y = stick(p, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y);

    for (std::size_t i = 0; i < g_controls.size(); ++i)
    {
      const u8 value = pad_value(p, g_map[i]);
      if (g_controls[i].gc == GAS)
        s.triggerRight = std::max(s.triggerRight, value);
      else if (g_controls[i].gc == BRAKE)
        s.triggerLeft = std::max(s.triggerLeft, value);
      else if (value >= 0x40)
        s.button |= static_cast<u16>(g_controls[i].gc);
    }

    if (p == 0 && g_machine == 0 && g_drives)
    {
      /* a steering wheel, unless the stick is held over; the pedal pressed further counts */
      int steer, gas, brake;
      if (plat_wheel_read(&steer, &gas, &brake))
      {
        if (std::abs(x) < 8000)
          x = steer;
        s.triggerRight = std::max(s.triggerRight, static_cast<u8>(std::clamp(gas >> 8, 0, 255)));
        s.triggerLeft = std::max(s.triggerLeft, static_cast<u8>(std::clamp(brake >> 8, 0, 255)));
      }
    }

    constexpr int LEVER = 16000;
    if (pressed(p, RETRO_DEVICE_ID_JOYPAD_UP) || (g_stick_is_dpad && y < -LEVER))
      s.button |= PAD_BUTTON_UP;
    if (pressed(p, RETRO_DEVICE_ID_JOYPAD_DOWN) || (g_stick_is_dpad && y > LEVER))
      s.button |= PAD_BUTTON_DOWN;
    if (pressed(p, RETRO_DEVICE_ID_JOYPAD_LEFT) || (g_stick_is_dpad && x < -LEVER))
      s.button |= PAD_BUTTON_LEFT;
    if (pressed(p, RETRO_DEVICE_ID_JOYPAD_RIGHT) || (g_stick_is_dpad && x > LEVER))
      s.button |= PAD_BUTTON_RIGHT;
    if (pressed(p, RETRO_DEVICE_ID_JOYPAD_START))
      s.button |= PAD_BUTTON_START;

    s.stickX = axis(x);
    s.stickY = axis(-y);
    s.substickX = axis(stick(p, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_X));
    s.substickY = axis(-stick(p, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y));

    if (g_touches && p == 0)
      touch(x, y, &s);

    /* The cabinet's own buttons are the first pad's: Dolphin reads a coin there alone */
    coin |= pressed(p, RETRO_DEVICE_ID_JOYPAD_SELECT);
  }

  if (coin)
    pads[0].switches |= SWITCH_COIN;
  if (pressed(0, RETRO_DEVICE_ID_JOYPAD_R3))
    pads[0].switches |= SWITCH_SERVICE;
  static bool test_was_down;
  const bool test = pressed(0, RETRO_DEVICE_ID_JOYPAD_L3);
  if (test && AMMediaboard::GetTestMenu())
    pads[0].switches |= SWITCH_TEST;
  else if (test && !test_was_down)
    show_message("The test menu needs the board's firmware: segaboot.gcm in the BIOS folder.");
  test_was_down = test;

  const std::lock_guard lock(g_pads_mutex);
  g_pads = pads;
}

/* ---------------------------------------------------------------- the picture */

void lock_queue()
{
  if (vk && vk->lock_queue)
    vk->lock_queue(vk->handle);
}

void unlock_queue()
{
  if (vk && vk->unlock_queue)
    vk->unlock_queue(vk->handle);
}

Vulkan::Host::Device g_device; /* the first machine's own, which the others share */

bool create_device(retro_vulkan_context* context, VkInstance instance, VkPhysicalDevice gpu,
                   VkSurfaceKHR, PFN_vkGetInstanceProcAddr get_instance_proc_addr, const char**,
                   unsigned, const char**, unsigned, const VkPhysicalDeviceFeatures*)
{
  Vulkan::Host::Callbacks callbacks;
  callbacks.get_instance_proc_addr = get_instance_proc_addr;
  callbacks.instance = instance;
  callbacks.gpu = gpu;
  callbacks.lock_queue = lock_queue;
  callbacks.unlock_queue = unlock_queue;

  Vulkan::Host::Device& device = g_device;
  if (!Vulkan::Host::CreateDevice(callbacks, &device))
  {
    say("Vulkan: Dolphin's device couldn't be made");
    return false;
  }
  *context = {};
  context->gpu = gpu;
  context->device = device.device;
  context->queue = device.queue;
  context->queue_family_index = device.queue_family;
  context->presentation_queue = device.queue;
  context->presentation_queue_family_index = device.queue_family;
  return true;
}

const retro_hw_render_context_negotiation_interface_vulkan negotiation = {
    RETRO_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE_VULKAN,
    RETRO_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE_VULKAN_VERSION,
    nullptr,
    create_device,
    nullptr,
};

void tell_first_picture()
{
  /* (Dolphin presents one blank frame of its own as its renderer starts, before the game runs) */
  if (!g_picture && is_running())
  {
    g_picture = true;
    say("the game's first picture, %.1f s after booting",
        std::chrono::duration<double>(Clock::now() - g_boot_time).count());
  }
}

/* New pictures of each linked machine since retro_triforce_slowest_pictures was last asked */
std::array<unsigned, TRIFORCE_MOST_MACHINES> g_pictures;

/* The linked machines' newest frames in one: true when any of them has a new one */
bool take_joined_frame(Vulkan::Host::Frame* joined)
{
  static std::array<Vulkan::Host::Frame, TRIFORCE_MOST_MACHINES> frames;
  bool any = Vulkan::Host::TakeFrame(&frames[0]);
  g_pictures[0] += any;
  for (unsigned i = 1; i < g_machines; ++i)
  {
    Vulkan::Host::Frame& frame = frames[i];
    const bool taken = g_others[i - 1]->take_frame(&frame.image, &frame.width, &frame.height);
    g_pictures[i] += taken;
    any |= taken;
  }
  return any && Vulkan::Host::JoinFrames(frames.data(), g_machines, joined);
}

unsigned picture_width()
{
  const unsigned height = 480 * g_scale;
  return split() ? 640 * g_scale * g_machines + std::max(2u, height / 270) * (g_machines - 1) : 640 * g_scale;
}

void show_frame()
{
  Vulkan::Host::Frame frame;
  const unsigned width = picture_width();
  const unsigned height = Vulkan::Host::GetFrameHeight();
  if (!vk || !(split() ? take_joined_frame(&frame) : Vulkan::Host::TakeFrame(&frame)))
  {
    video_cb(nullptr, width, height, 0);
    return;
  }

  static retro_vulkan_image image;
  image = {};
  image.image_view = frame.view;
  image.image_layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  image.create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  image.create_info.image = frame.image;
  image.create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
  image.create_info.format = VK_FORMAT_R8G8B8A8_UNORM;
  image.create_info.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vk->set_image(vk->handle, &image, 0, nullptr, VK_QUEUE_FAMILY_IGNORED);
  video_cb(RETRO_HW_FRAME_BUFFER_VALID, frame.width, frame.height, 0);
  ++g_shown;
  tell_first_picture();
}

/* ---------------------------------------------------------------- the sound */

size_t take_sound(s16* samples, size_t count)
{
  SoundStream* const stream = system_().GetSoundStream();
  return stream ? stream->GetMixer()->Mix(samples, count) : 0;
}

void play_sound()
{
  static double due;
  due += SAMPLE_RATE / FIELD_RATE;
  const auto count = static_cast<std::size_t>(due);
  due -= static_cast<double>(count);

  static std::array<s16, 2 * 1024> samples;
  bool any = take_sound(samples.data(), count) == count;
  if (!any)
    samples.fill(0);
  if (split())
  {
    /* the machines' sounds together, each a little lower so that they seldom reach the limit */
    static std::array<s32, 2 * 1024> sum;
    static std::array<s16, 2 * 1024> more;
    for (std::size_t i = 0; i < count * 2; ++i)
      sum[i] = samples[i];
    for (const triforce_machine* const other : others())
    {
      if (other->sound(more.data(), count) != count)
        continue;
      any = true;
      for (std::size_t i = 0; i < count * 2; ++i)
        sum[i] += more[i];
    }
    for (std::size_t i = 0; i < count * 2; ++i)
      samples[i] = static_cast<s16>(std::clamp(sum[i] * 7 / 10, -32768, 32767));
  }
  if (audio_batch_cb && any)
  {
    audio_batch_cb(samples.data(), count);
    for (std::size_t i = 0; i < count * 2; ++i)
      g_loudest = std::max(g_loudest, std::abs(static_cast<int>(samples[i])));
  }
}

/* ---------------------------------------------------------------- the log's account of how the game goes */

/* Every 5 seconds in its first 3 minutes, then once a minute: a black picture's log says whether the game stands still
 * (no fields; where its CPU is), draws nothing, or hands over frames that aren't seen */
/* Mario Kart Arcade GP 2: how its checks were skipped, told once and whenever it changes */
void tell_boot_check()
{
  static Triforce::MarioKartGP2BootCheck told;

  const Triforce::MarioKartGP2BootCheck check = Triforce::GetMarioKartGP2BootCheck();
  if (AMMediaboard::GetGameType() != AMMediaboard::MarioKartGP2 || check.way == told.way)
    return;
  told = check;
  if (check.way == Triforce::MarioKartGP2BootCheck::Way::Linked)
  {
    say("Mario Kart Arcade GP 2: cabinet %u of %u, looking for the others", g_machine + 1, g_machines);
    return;
  }
  if (g_machines > 1)
  {
    say("Mario Kart Arcade GP 2: not the revision the link is known for (USA, 2007/02/07)");
    show_message("This version of the game can't be linked: split screen needs Mario Kart Arcade GP 2 (USA).", 900);
    return;
  }
  if (check.way == Triforce::MarioKartGP2BootCheck::Way::Code)
  {
    say("Mario Kart Arcade GP 2: boot and link checks skipped, from %08x", check.address);
    return;
  }
  const auto& memory = system_().GetMemory();
  say("Mario Kart Arcade GP 2: a revision Dolphin has no code for (%08x %08x, %08x %08x): the board's switch instead",
      memory.Read_U32(0x2E858), memory.Read_U32(0x2EB6C), memory.Read_U32(0x2E8B8), memory.Read_U32(0x2EBCC));
}

void account()
{
  static Clock::time_point next;
  static u64 fields_before;
  static u32 frames_before;
  static u64 faults_before;
  static int told;

  const auto now = Clock::now();
  if (now < next)
    return;
  const bool first = told++ == 0;
  next = now + std::chrono::seconds(told < 36 ? 5 : 60);

  const u64 fields = g_gate.fields();
  const u32 frames = Vulkan::Host::GetFrameCount();
  const EMM::FaultCounts faults = EMM::GetFaultCounts();
  if (!first)
  {
    const auto& cpu = system_().GetPPCState();
    const auto [took, longest] = g_gate.take_times();
    say("a field took %.1f ms of the emulated CPU's thread on average, %.1f at most",
        took / std::max<u64>(fields - fields_before, 1), longest);
    if (SoundStream* const stream = system_().GetSoundStream())
    {
      const auto [repeats, skips] = stream->GetMixer()->TakeGaps();
      if (repeats || skips)
        say("the game's sound: too little of it %u times, too much %u times", repeats, skips);
    }
    say("%.0f s: %llu fields, %u frames (%u shown), %u draw calls in the last; sound's peak %d; CPU at %08x, lr %08x, "
        "msr %08x; %llu faults, %llu ignored, the last at %llx%s",
        std::chrono::duration<double>(now - g_boot_time).count(),
        static_cast<unsigned long long>(fields - fields_before), frames - frames_before, g_shown,
        g_draws.load(), g_loudest, cpu.pc, cpu.spr[SPR_LR], cpu.msr.Hex,
        static_cast<unsigned long long>(faults.handled - faults_before),
        static_cast<unsigned long long>(faults.ignored),
        static_cast<unsigned long long>(faults.last_address),
        is_running() ? "" : "; not running");
  }
  fields_before = fields;
  frames_before = frames;
  faults_before = faults.handled;
  g_shown = 0;
  g_loudest = 0;
}

/* ---------------------------------------------------------------- a game that stands still */

/* When no field has ended for a while, the log gets where Dolphin's CPU and GPU threads are: each is sent a signal, whose
 * handler copies its registers and stack. The addresses are told from retro_run, for the build's symbols. */
constexpr int STALL_SIGNAL = SIGUSR2;
constexpr auto STALL_AFTER = std::chrono::seconds(4);
constexpr int STALL_REPORTS = 3; /* the last one, 12 seconds in, is no slow load any more */

struct ThreadLook
{
  const char* name;
  std::atomic<bool> known{false};
  pthread_t thread{};
  uintptr_t top = 0; /* an address of its stack in use whenever it runs Dolphin's loop */
  std::atomic<bool> taken{false};
  uintptr_t rip = 0, rsp = 0;
  std::array<uintptr_t, 4096> stack;
  size_t words = 0;
};
ThreadLook g_cpu_look{"CPU"};
ThreadLook g_gpu_look{"GPU"};

/* On the thread itself */
void look_register(ThreadLook& look)
{
  if (look.known)
    return;
  look.thread = pthread_self();
  look.top = reinterpret_cast<uintptr_t>(__builtin_frame_address(0));
  look.known = true;
}

struct sigaction g_look_before;

void on_look(int signal, siginfo_t* info, void* raw)
{
  const pthread_t self = pthread_self();
  ThreadLook* look = nullptr;
  for (ThreadLook* const each : {&g_cpu_look, &g_gpu_look})
  {
    if (each->known && !each->taken && pthread_equal(each->thread, self))
    {
      look = each;
      break;
    }
  }
  if (!look)
  {
    /* another linked machine's thread */
    if ((g_look_before.sa_flags & SA_SIGINFO) && g_look_before.sa_sigaction)
      g_look_before.sa_sigaction(signal, info, raw);
    return;
  }
#ifdef __PROSPERO__
  /* the console's registers start 64 bytes in (ps5platform/context.h) */
  const auto* const registers = reinterpret_cast<const mcontext_t*>(static_cast<const char*>(raw) + 64);
  look->rip = registers->mc_rip;
  look->rsp = registers->mc_rsp;
#else
  const auto* const context = static_cast<const ucontext_t*>(raw);
  look->rip = context->uc_mcontext.gregs[REG_RIP];
  look->rsp = context->uc_mcontext.gregs[REG_RSP];
#endif
  const uintptr_t from = look->rsp & ~uintptr_t{7};
  const uintptr_t to = std::max(look->top, (from | 0xfff) + 1); /* (never past what is mapped) */
  look->words = std::min<size_t>((to - from) / 8, look->stack.size());
  for (size_t i = 0; i < look->words; ++i)
    look->stack[i] = reinterpret_cast<const uintptr_t*>(from)[i];
  look->taken = true;
}

void look_at(ThreadLook& look)
{
  if (!look.known)
  {
    say("standing still: the %s thread isn't known yet", look.name);
    return;
  }
  look.taken = false;
  const int rc = pthread_kill(look.thread, STALL_SIGNAL);
  for (int i = 0; rc == 0 && !look.taken && i < 100; ++i)
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  if (!look.taken)
  {
    say("standing still: the %s thread doesn't answer (%d)", look.name, rc);
    return;
  }

  const auto base = reinterpret_cast<uintptr_t>(&retro_run);
  const auto offset = [base](uintptr_t address) { return static_cast<long long>(address - base); };
  say("standing still: the %s thread is at %llx (retro_run%+lld), stack %llx, %zu words", look.name,
      static_cast<unsigned long long>(look.rip), offset(look.rip), static_cast<unsigned long long>(look.rsp),
      look.words);
  std::string line;
  int found = 0;
  for (size_t i = 0; i < look.words && found < 96; ++i)
  {
    const long long at = offset(look.stack[i]);
    if (at < -0x4000000 || at > 0x4000000)
      continue;
    char text[32];
    snprintf(text, sizeof(text), " %+lld", at);
    line += text;
    if (++found % 12 == 0)
    {
      say("  %s:%s", look.name, line.c_str());
      line.clear();
    }
  }
  if (!line.empty())
    say("  %s:%s", look.name, line.c_str());
}

void look_install()
{
  struct sigaction action{};
  action.sa_sigaction = on_look;
  action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART;
  sigemptyset(&action.sa_mask);
  if (sigaction(STALL_SIGNAL, &action, &g_look_before) != 0)
    say("a game standing still can't be looked into: no signal");
}

/* A start that stood still leaves this file; the next one then runs Dolphin's CPU and GPU on one thread, which has
 * nothing to wait for between the two. It holds the build that left it: another build tries both threads again. */
constexpr char BUILD[] = __DATE__ " " __TIME__;
std::string stall_file()
{
  return File::GetUserPath(D_USER_IDX) + "stood-still";
}
bool g_one_thread;

void watch_stall(bool finished)
{
  static Clock::time_point last;
  static int in_a_row;
  static int looks;

  const auto now = Clock::now();
  if (finished || !is_running() || last == Clock::time_point{})
  {
    last = now;
    in_a_row = 0;
    return;
  }
  if (now - last < STALL_AFTER || in_a_row >= STALL_REPORTS)
    return;
  last = now;
  if (++in_a_row == STALL_REPORTS)
  {
    File::WriteStringToFile(stall_file(), BUILD);
    if (!g_one_thread)
      show_message("The game stands still. Close it and start it again: it will then run in a simpler way.", 1800);
  }
  if (++looks > 12)
    return; /* (enough for one log) */
  look_at(g_cpu_look);
  look_at(g_gpu_look);
}

/* ---------------------------------------------------------------- a game's first start */

/* (kept beside the backup memory, once the levers are adjusted) */
std::string levers_file(const std::string& game_id)
{
  return File::GetUserPath(D_TRIUSER_IDX) + "levers_" + game_id;
}

void adjustment_expect(const std::string& game_id)
{
  const std::string title = game_id.substr(1, 2);
  const std::string backup = File::GetUserPath(D_TRIUSER_IDX) + "tribackup_" + game_id + ".bin";
  const bool striker_2006 = title == "LJ" || title == "LK" || title == "LL";
  const bool striker_4 =
      title == "HJ" || title == "HN" || title == "HZ" || title == "JA" || title == "JJ";
  const bool f_zero = title == "GG" || title == "HA";
  if (striker_2006 || striker_4 || f_zero)
  {
    /* "waiting" is kept until it's done: a game left before that is adjusted at its next start. (A Virtua Striker 4 or
     * an F-Zero AX with a backup memory and no such file was adjusted by its player, before the app did it.) */
    std::string state;
    if (!File::ReadFileToString(levers_file(game_id), state))
      state = striker_2006 || !File::Exists(backup) ? "waiting" : "adjusted";
    if (state == "waiting")
    {
      g_levers_from = f_zero ? LEVERS_FROM_F_ZERO : LEVERS_FROM_STRIKER;
      g_levers = 0;
      File::CreateFullPath(levers_file(game_id));
      File::WriteStringToFile(levers_file(game_id), state);
    }
  }
}

void adjustment_field()
{
  if (g_levers >= 0)
  {
    /* (moved before the screen is there, a lever's way is missed, and the game then waits for it for good) */
    if (g_drives && g_levers >= F_ZERO_WHEEL_CHECKED && !Triforce::IsFZeroAXWheelReady())
      return;
    const int field = ++g_levers;
    if (field == g_levers_from - 60)
      show_message(g_drives ? "First start: the wheel and pedals are being adjusted for you. It takes a few seconds." :
                              "First start: the levers are being adjusted for you. It takes a few seconds.",
                   480);
    if (field >= g_levers_from + LEVERS_STEPS * LEVERS_STEP)
    {
      g_levers = -1;
      File::WriteStringToFile(levers_file(SConfig::GetInstance().GetGameID()), "adjusted");
    }
  }
}

/* ---------------------------------------------------------------- the machines' own checks, at full speed */

/* F-Zero AX turns its wheel's motor for 45 seconds at each start, and Mario Kart Arcade GP looks for other cabinets for
 * 60: until the game itself begins, as many fields are run in a frame of the app as there is time for */
constexpr auto CHECKS_TIME = std::chrono::milliseconds(11); /* of a frame's 16.7 */
constexpr u64 CHECKS_MOST_FIELDS = 6000;
constexpr unsigned CHECKS_DRAWS = 20; /* (Mario Kart's checks draw 5 at most, the game itself a hundred) */
constexpr int CHECKS_DRAWN = 10; /* this many pictures in a row: GP 2 draws 178 for three before its countdown */
int g_checks_drawn;
bool g_checks = true;

bool in_checks()
{
  if (!g_checks)
    return false;
  switch (AMMediaboard::GetGameType())
  {
  case AMMediaboard::FZeroAX:
  case AMMediaboard::FZeroAXMonster:
    g_checks = !Triforce::IsFZeroAXWheelReady();
    break;
  case AMMediaboard::MarioKartGP:
  case AMMediaboard::MarioKartGP2:
    g_checks_drawn = g_draws < CHECKS_DRAWS ? 0 : g_checks_drawn + 1;
    g_checks = g_checks_drawn < CHECKS_DRAWN;
    break;
  default:
    g_checks = false;
    return false;
  }
  if (g_gate.fields() > CHECKS_MOST_FIELDS)
    g_checks = false;
  if (!g_checks)
    say("the machine's checks took %.1f s, %llu fields",
        std::chrono::duration<double>(Clock::now() - g_boot_time).count(),
        static_cast<unsigned long long>(g_gate.fields()));
  return g_checks;
}

/* ---------------------------------------------------------------- the wheel's motor, and the controller's */

/* The force the game asks of its cabinet's wheel (Core/HW/Triforce/WheelForce.h), each frame:
 * - on a steering wheel as it is: the Mario Karts' spring, friction and push, F-Zero AX's push against the turn;
 * - on the controller what can be felt there. The Mario Karts' push is a hit or a rough road, so it is the rumble. F-Zero
 *   AX only ever pushes against the turn, harder the longer it lasts, and lets go at once as the machine hits something:
 *   that is a hit, unless the player let go of the turn. */
constexpr float F_ZERO_FULL = 64.0f;   /* its hardest turns ask for 51 */
constexpr int F_ZERO_HIT = 12;         /* let go of by this much from one picture to the next (28 in a hard hit) */
constexpr float F_ZERO_HARD_HIT = 28.0f;
constexpr int F_ZERO_STEERED = 12;     /* of the stick's 128: the player's own doing */
constexpr int F_ZERO_LATE = 4;
constexpr float SPRING_MOST = 1.5f;    /* the Mario Karts' spring is 40 of 127, light on a G29 */
constexpr float RUMBLE_FADE = 0.8f;    /* a frame: the Mario Karts' hits last two, too short to feel */
constexpr int FORCE_STALE = 60;        /* frames without a request: the game is loading */

struct
{
  u32 count;
  int stale;
  int push, steer; /* at the last request */
  int steered;     /* requests to go in which letting go is the player's: the game answers a picture late */
  float rumble;
  u16 rumble_sent;
} g_force;

void rumble_send(float level)
{
  g_force.rumble = level < 0.05f ? 0.0f : level;
  const u16 strength = static_cast<u16>(std::min(g_force.rumble, 1.0f) * 65535.0f);
  if (rumble_cb && (strength || g_force.rumble_sent))
  {
    rumble_cb(g_machine, RETRO_RUMBLE_STRONG, strength);
    rumble_cb(g_machine, RETRO_RUMBLE_WEAK, strength / 2);
  }
  g_force.rumble_sent = strength;
}

void force_off()
{
  if (g_machine == 0)
    plat_wheel_force(false, 0, 0, 0, 0, 0, 0);
  rumble_send(0.0f);
}

void force_frame()
{
  if (!g_drives)
    return;
  const Triforce::WheelForce force = Triforce::GetWheelForce();
  const bool fresh = force.count != g_force.count;
  g_force.count = force.count;
  g_force.stale = fresh ? 0 : std::min(g_force.stale + 1, FORCE_STALE);
  if (g_checks || !force.on || g_force.stale >= FORCE_STALE)
  {
    g_force.push = 0;
    force_off();
    return;
  }

  const auto part = [](float of_full) { return static_cast<int>(std::clamp(of_full, -1.0f, 1.0f) * 32767.0f); };
  float level = g_force.rumble * RUMBLE_FADE;
  if (const auto game = AMMediaboard::GetGameType();
      game == AMMediaboard::FZeroAX || game == AMMediaboard::FZeroAXMonster)
  {
    if (fresh)
    {
      const int steer = g_pads[0].stickX; /* (this thread's own to write) */
      const int let_go = std::abs(g_force.push) - std::abs(force.push);
      g_force.steered = std::abs(steer - g_force.steer) >= F_ZERO_STEERED ? F_ZERO_LATE : std::max(g_force.steered - 1, 0);
      if (let_go >= F_ZERO_HIT && g_force.steered == 0)
        level = std::max(level, std::min(let_go / F_ZERO_HARD_HIT, 1.0f));
      g_force.steer = steer;
    }
    plat_wheel_force_most(0, 0);
    plat_wheel_force(true, 0, 0, 0, part(force.push / F_ZERO_FULL), 0, 0);
  }
  else
  {
    const float spring = force.spring / 127.0f;
    level = std::max(level, std::abs(force.push) / 127.0f);
    if (g_machine == 0) /* (player 1 has the wheel; the others' controllers rumble) */
    {
      plat_wheel_force_most(static_cast<int>(std::min(spring * SPRING_MOST, 1.0f) * 255.0f), 255);
      plat_wheel_force(true, part(spring * 2.0f), 0, part(force.friction / 127.0f), part(force.push / 127.0f), 0, 0);
    }
  }
  g_force.push = force.push;
  rumble_send(level);
}

/* ---------------------------------------------------------------- the start and the end */

/* The board's firmware (segaboot.gcm: the test menu), from the app's BIOS folder to where Dolphin looks for it */
void install_firmware()
{
  const char* bios = nullptr;
  if (!environ_cb(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &bios) || !bios)
    return;
  const std::string from = std::string(bios) + "/segaboot.gcm";
  const std::string to = File::GetUserPath(D_TRIUSER_IDX) + "segaboot.gcm";
  if (!File::Exists(from) || (File::Exists(to) && File::GetSize(from) == File::GetSize(to)))
    return;
  say("the board's firmware, %s: %s", from.c_str(), File::Copy(from, to, true) ? "installed" : "not copied");
}

void configure()
{
  Config::SetBase(Config::MAIN_GFX_BACKEND, std::string("Vulkan"));
  Config::SetBase(Config::MAIN_AUDIO_BACKEND, std::string(BACKEND_HOST));
  Config::SetBase(Config::MAIN_AUDIO_BUFFER_SIZE, 32);
  Config::SetBase(Config::MAIN_AUDIO_MUTE_ON_DISABLED_SPEED_LIMIT, false);
  Config::SetBase(Config::MAIN_EMULATION_SPEED, 0.0f); /* the Gate is the limit */
  Config::SetBase(Config::MAIN_SKIP_IPL, true);
  std::string build;
  g_one_thread = File::ReadFileToString(stall_file(), build) && build == BUILD;
  if (g_one_thread)
    say("a game stood still before: the CPU and the GPU on one thread (%s)", stall_file().c_str());
  Config::SetBase(Config::MAIN_CPU_THREAD, !g_one_thread);
  Config::SetBase(Config::MAIN_DSP_HLE, true);
  Config::SetBase(Config::MAIN_OSD_MESSAGES, false);
  Config::SetBase(Config::MAIN_USE_PANIC_HANDLERS, true); /* to on_alert */
  Config::SetBase(Config::MAIN_INPUT_BACKGROUND_INPUT, true);

  Config::SetBase(Config::GFX_EFB_SCALE, static_cast<int>(g_scale));
  Config::SetBase(Config::GFX_VSYNC, false);
  /* a shader not made yet is drawn by the ubershaders meanwhile, so the game never waits for one */
  Config::SetBase(Config::GFX_SHADER_COMPILATION_MODE, ShaderCompilationMode::AsynchronousUberShaders);
  Config::SetBase(Config::GFX_WAIT_FOR_SHADERS_BEFORE_STARTING, false);
  Config::SetBase(Config::GFX_SHADER_COMPILER_THREADS, 2);
  /* the whole of the board's picture on the whole frame, which the app shows as 4:3 */
  Config::SetBase(Config::GFX_ASPECT_RATIO, AspectMode::Stretch);
  /* states without the GPU's copies: they are remade as the game draws, and would make a state's size (which the app
   * asks once for a game) change by tens of MB */
  Config::SetBase(Config::GFX_SAVE_TEXTURE_CACHE_TO_STATE, false);
  Vulkan::Host::SetFrameSize(640 * g_scale, 480 * g_scale);
}

bool start_game();

void context_reset()
{
  if (!environ_cb(RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE, &vk) || !vk ||
      vk->interface_type != RETRO_HW_RENDER_INTERFACE_VULKAN)
  {
    say("no Vulkan interface from the host");
    vk = nullptr;
    g_failed = true;
    return;
  }
  if (g_started || !g_boot)
    return;

  if (g_machines > 1)
  {
    /* one signal handler for the faults of all the machines' recompiled code, there before any of them runs */
    EMM::SetOtherFaultHandler([](uintptr_t address, void* registers) {
      return std::ranges::any_of(others(), [&](const triforce_machine* other) {
        return other->take_fault(address, registers);
      });
    });
    EMM::InstallExceptionHandler();
  }
  if (!start_game())
    return;

  const Vulkan::Host::Callbacks& callbacks = Vulkan::Host::GetCallbacks();
  const triforce_device device = {callbacks.get_instance_proc_addr, callbacks.instance, callbacks.gpu,
                                  g_device.device, g_device.queue, g_device.queue_family,
                                  callbacks.lock_queue, callbacks.unlock_queue};
  for (const triforce_machine* const other : others())
  {
    if (!other->start(&device))
    {
      show_message("The linked machines didn't all start: the log says why.");
      g_failed = true;
    }
  }
}

void context_destroy()
{
  vk = nullptr;
}

/* The game's start, with the renderer's device there */
bool start_game()
{
  g_boot_time = Clock::now();
  g_field_hook = GetVideoEvents().vi_end_field_event.Register([] {
    look_register(g_cpu_look);
    g_gate.field_end();
  });
  g_frame_hook = GetVideoEvents().after_frame_event.Register(
      [](const Core::System&) {
        look_register(g_gpu_look);
        g_draws = static_cast<unsigned>(g_stats.this_frame.num_draw_calls);
      });
  look_install();
  Pad::SetHostStatusFunction(pad_status);

  g_booted = true;
  WindowSystemInfo wsi;
  wsi.type = WindowSystemType::Headless;
  if (!BootManager::BootCore(system_(), std::move(g_boot), wsi))
  {
    say("the game didn't boot");
    g_failed = true;
    return false;
  }
  buttons_load();
  g_started = true;
  say("booting %s (%s)", SConfig::GetInstance().GetTitleDescription().c_str(),
      SConfig::GetInstance().GetGameID().c_str());
  return true;
}
}  // namespace

/* ---------------------------------------------------------------- what Dolphin asks of its host (Core/Host.h) */

std::vector<std::string> Host_GetPreferredLocales()
{
  return {};
}
bool Host_UIBlocksControllerState()
{
  return false;
}
bool Host_RendererHasFocus()
{
  return true;
}
bool Host_RendererHasFullFocus()
{
  return true;
}
bool Host_RendererIsFullscreen()
{
  return true;
}
bool Host_TASInputHasFocus()
{
  return false;
}
void Host_Message(HostMessageID)
{
}
void Host_PPCSymbolsChanged()
{
}
void Host_PPCBreakpointsChanged()
{
}
void Host_RequestRenderWindowSize(int, int)
{
}
void Host_UpdateDisasmDialog()
{
}
void Host_JitCacheInvalidation()
{
}
void Host_JitProfileDataWiped()
{
}
void Host_UpdateTitle(const std::string&)
{
}
void Host_YieldToUI()
{
}
void Host_TitleChanged()
{
}
void Host_UpdateDiscordClientID(const std::string&)
{
}
bool Host_UpdateDiscordPresenceRaw(const std::string&, const std::string&, const std::string&,
                                   const std::string&, const std::string&, const std::string&,
                                   const int64_t, const int64_t, const int, const int)
{
  return false;
}
std::unique_ptr<GBAHostInterface> Host_CreateGBAHost(std::weak_ptr<HW::GBA::Core>)
{
  return nullptr;
}

/* ---------------------------------------------------------------- libretro */

#pragma GCC visibility push(default) /* (a shared library of the core, on a PC) */
extern "C" {

void retro_set_environment(retro_environment_t cb)
{
  environ_cb = cb;
  retro_log_callback logging;
  if (cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &logging))
    log_cb = logging.log;
}
void retro_set_video_refresh(retro_video_refresh_t cb)
{
  video_cb = cb;
}
void retro_set_audio_sample(retro_audio_sample_t)
{
}
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb)
{
  audio_batch_cb = cb;
}
void retro_set_input_poll(retro_input_poll_t cb)
{
  input_poll_cb = cb;
}
void retro_set_input_state(retro_input_state_t cb)
{
  input_state_cb = cb;
}
void retro_set_controller_port_device(unsigned, unsigned)
{
}
void retro_init(void)
{
}
void retro_deinit(void)
{
}
unsigned retro_api_version(void)
{
  return RETRO_API_VERSION;
}

void retro_get_system_info(retro_system_info* info)
{
  *info = {};
  info->library_name = "Dolphin (Triforce)";
  info->library_version = "TriforceStation";
  info->valid_extensions = "iso|gcm|rvz|ciso|gcz|wia|zip|chd|cue";
  info->need_fullpath = true;
  info->block_extract = true;
}

void retro_get_system_av_info(retro_system_av_info* info)
{
  *info = {};
  info->geometry.base_width = picture_width();
  info->geometry.base_height = 480 * g_scale;
  info->geometry.max_width = picture_width();
  info->geometry.max_height = 480 * g_scale;
  info->geometry.aspect_ratio = static_cast<float>(picture_width()) / static_cast<float>(480 * g_scale);
  info->timing.fps = FIELD_RATE;
  info->timing.sample_rate = SAMPLE_RATE;
}

/* Dolphin's own start, before any game's */
static void start_dolphin()
{
  const char* saves = nullptr;
  if (!environ_cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &saves) || !saves)
    saves = DOLPHIN_DATA_ROOT;
  File::SetSysDirectory(g_sys_dir);
  /* each linked machine has its own: a cabinet's settings and records are its board's */
  UICommon::SetUserDirectory(std::string(saves) + (g_hidden ? "/dolphin-server/" :
                                                       split()  ? "/dolphin-player" + std::to_string(g_machine + 1) + "/" :
                                                                  "/dolphin/"));
  UICommon::CreateDirectories();

  Common::RegisterMsgAlertHandler(on_alert);
  UICommon::Init();
  g_ui_common_up = true;

  auto* const log = Common::Log::LogManager::GetInstance();
  log->RegisterListener(Common::Log::LogListener::LOG_WINDOW_LISTENER, std::make_unique<HostLog>());
  log->EnableListener(Common::Log::LogListener::LOG_WINDOW_LISTENER, true);
  log->EnableListener(Common::Log::LogListener::CONSOLE_LISTENER, false);
  log->EnableListener(Common::Log::LogListener::FILE_LISTENER, false);
  log->SetConfigLogLevel(Common::Log::LogLevel::LWARNING);
  for (const auto type : {Common::Log::LogType::BOOT, Common::Log::LogType::CORE,
                          Common::Log::LogType::VIDEO, Common::Log::LogType::HOST_GPU,
                          Common::Log::LogType::AMMEDIABOARD, Common::Log::LogType::AMMEDIABOARD_NET, Common::Log::LogType::DISCIO,
                          Common::Log::LogType::MEMMAP, Common::Log::LogType::DYNA_REC,
                          Common::Log::LogType::SERIALINTERFACE_AMBB})
  {
    log->SetEnable(type, true);
  }

  configure();
  VideoBackendBase::ActivateBackend(Config::Get(Config::MAIN_GFX_BACKEND));
  WindowSystemInfo wsi;
  wsi.type = WindowSystemType::Headless;
  UICommon::InitControllers(wsi);
  install_firmware();
}

static bool open_game(const char* path);

bool retro_load_game(const retro_game_info* game)
{
  if (!game || !game->path || !open_game(game->path))
    return false;

  if (split() && std::get<BootParameters::Disc>(g_boot->parameters).volume->GetGameID() != "GNLE82")
  {
    say("not a game known to link: %s", std::get<BootParameters::Disc>(g_boot->parameters).volume->GetGameID().c_str());
    show_message("Split screen is for Mario Kart Arcade GP 2 (USA) so far: turn it off for this disc in Settings > Controls.", 600);
    g_boot.reset();
    return false;
  }
  for (unsigned i = 1; i < g_machines; ++i)
  {
    const bool server = !g_server_path.empty();
    const triforce_setup setup = {server ? g_server_path.c_str() : game->path, g_sys_dir.c_str(), i, g_machines,
                                  server ? 1 : g_scale, server, environ_cb, input_state_cb};
    if (!g_others[i - 1]->load(&setup))
    {
      g_boot.reset();
      return false;
    }
  }

  retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
  environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format);
  retro_hw_render_callback hw_render{};
  hw_render.context_type = RETRO_HW_CONTEXT_VULKAN;
  hw_render.version_major = VK_API_VERSION_1_1;
  hw_render.context_reset = context_reset;
  hw_render.context_destroy = context_destroy;
  if (!environ_cb(RETRO_ENVIRONMENT_SET_HW_RENDER, &hw_render))
  {
    say("the host has no Vulkan for the core");
    return false;
  }
  environ_cb(RETRO_ENVIRONMENT_SET_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE,
             const_cast<retro_hw_render_context_negotiation_interface_vulkan*>(&negotiation));
  return true;
}

/* The game's disc, opened by Dolphin, for this machine to start (g_boot) */
static bool open_game(const char* path)
{
  if (g_booted)
  {
    say("a game has run in this process already"); /* (the header) */
    return false;
  }
  say("loading %s", path);
  if (!g_ui_common_up)
    start_dolphin(); /* once: it stays up when a game can't be loaded, for the next one */

  std::vector<std::string> folders;
  while (const char* const folder = game_folder(static_cast<int>(folders.size())))
    folders.emplace_back(folder);
  DiscIO::TriforceGDReader::SetMoreFolders(std::move(folders));

  g_boot = BootParameters::GenerateFromFile(std::string(path));
  if (!g_boot)
  {
    const std::string problem = DiscIO::TriforceGDReader::TakeProblem();
    show_message(problem.empty() ? "This isn't a Triforce game Dolphin can read: a disc image, or a MAME set with its CHD." :
                                   problem.c_str(),
                 600);
    return false;
  }
  if (const auto* const disc = std::get_if<BootParameters::Disc>(&g_boot->parameters);
      !disc || disc->volume->GetVolumeType() != DiscIO::Platform::Triforce)
  {
    say("not a Triforce game");
    show_message("This isn't a Triforce game.");
    g_boot.reset();
    return false;
  }

  adjustment_expect(std::get<BootParameters::Disc>(g_boot->parameters).volume->GetGameID());

  retro_rumble_interface rumble{};
  rumble_cb = environ_cb(RETRO_ENVIRONMENT_GET_RUMBLE_INTERFACE, &rumble) ? rumble.set_rumble_state : nullptr;

  if (split())
    Triforce::SetMarioKartGP2Link(g_machine + 1, g_machines);
  return true;
}

bool retro_load_game_special(unsigned, const retro_game_info*, size_t)
{
  return false;
}

void retro_unload_game(void)
{
  g_boot.reset();
  if (!g_booted)
    return;

  /* (the first machine's signal handler serves the others: it goes last) */
  for (const triforce_machine* const other : others())
    other->stop();
  if (g_started)
  {
    say("the game stops");
    g_gate.open(); /* for good */
    Core::Stop(system_());
    Core::Shutdown(system_());
    g_started = false;
    say("the game stopped");
  }
  Pad::SetHostStatusFunction(nullptr);
  g_field_hook.reset();
  g_frame_hook.reset();
  force_off();
  /* The board's saves are on the disk now (Core::Shutdown). Dolphin's own end is left out: it only writes settings the
   * app gives it at each start, the process ends here anyway (g_booted), and a console crashed in it (0.1.10, Virtua
   * Striker 4 Ver.2006: a block of memory freed twice, as the Wii's settings were written). */
}

/* Before a field, on the app's thread */
static void before_field()
{
  Core::HostDispatchJobs(system_());
  if (Core::IsUninitialized(system_()) && !g_failed.exchange(true))
    show_message("The game stopped: Dolphin couldn't go on with it (the log says why).");
  read_pads();
}

/* A field of this machine, begun and then waited for; true when it ended in time. (A slow field, the game's loading or
 * a shader, doesn't hold the app's own screen for longer than this.) */
static void begin_field()
{
  if (is_running())
    g_gate.begin_field();
}
static bool end_field(unsigned milliseconds)
{
  return is_running() && g_gate.end_field(std::chrono::milliseconds(milliseconds));
}

/* After a frame's fields: the log, and what waits for fields */
static void after_fields(bool finished)
{
  tell_boot_check();
  account();
  watch_stall(finished);
}

/* A player's cabinet, and The Key of Avalon's server with it, which is let go on with its next field and not waited for:
 * a server behind its time is late with its answers, as over a network, and the cabinet stays at full speed. */
static bool g_server_finished; /* the server's last field */
static bool run_field_with_server(const triforce_machine* server)
{
  begin_field();
  g_server_finished = server->field_end(0);
  server->field_begin();
  return end_field(50);
}

/* A field of every linked machine at the same time. None begins its next one before all have ended the last, so that
 * each gets the messages the others sent in it, all of them and no newer ones (AMMediaboard::MeasureArrivals). True
 * once for each field, when all have ended it: the sound of one is taken then. */
constexpr auto MOST_WAIT = std::chrono::seconds(1); /* for a machine that loads or stands still */
static bool run_field()
{
  if (!g_server_path.empty())
    return run_field_with_server(others().front());

  static bool begun;
  static Clock::time_point since;
  const auto now = Clock::now();
  if (!begun || now - since > MOST_WAIT)
  {
    if (!begun && !others().empty())
    {
      AMMediaboard::MeasureArrivals();
      for (const triforce_machine* const other : others())
        other->field_arrivals();
    }
    begun = true;
    since = now;
    begin_field();
    for (const triforce_machine* const other : others())
      other->field_begin();
  }
  bool finished = end_field(50);
  for (const triforce_machine* const other : others())
    finished &= other->field_end(50);
  begun = !finished;
  return finished;
}

/* The machines' own checks run at full speed while all of them are at theirs: they look for each other in them */
static bool all_in_checks()
{
  bool all = in_checks();
  for (const triforce_machine* const other : others())
    all &= other->in_checks();
  return all;
}

void retro_run(void)
{
  input_poll_cb();
  if (!g_started)
  {
    video_cb(nullptr, picture_width(), 480 * g_scale, 0);
    return;
  }

  before_field();
  for (const triforce_machine* const other : others())
    other->read_pads();
  if (!is_running() && !g_failed)
    std::this_thread::sleep_for(std::chrono::milliseconds(5)); /* (Dolphin's threads are starting) */
  const auto start = Clock::now();
  bool finished = run_field();
  while (finished && all_in_checks() && Clock::now() - start < CHECKS_TIME)
  {
    adjustment_field();
    finished = run_field();
  }
  force_frame();
  show_frame();
  after_fields(finished);
  for (const triforce_machine* const other : others())
    other->account(g_server_path.empty() ? finished : g_server_finished);
  if (finished)
  {
    play_sound();
    adjustment_field();
  }
}

void retro_reset(void)
{
  if (is_running())
    system_().GetProcessorInterface().ResetButton_Tap();
}

/* (no states of linked machines: what is on its way between them isn't in one) */
size_t retro_serialize_size(void)
{
  if (g_machines > 1 || !wait_running())
    return 0;
  const GateOpen open;
  std::vector<u8> state;
  /* (with room: a state grows a little with what the board is doing) */
  return State::SaveToMemory(system_(), &state) ? state.size() + sizeof(u64) + 4 * 1024 * 1024 : 0;
}

bool retro_serialize(void* data, size_t size)
{
  if (g_machines > 1 || !wait_running())
    return false;
  const GateOpen open;
  std::vector<u8> state;
  if (!State::SaveToMemory(system_(), &state) || state.size() + sizeof(u64) > size)
    return false;
  const u64 used = state.size();
  std::memcpy(data, &used, sizeof(used));
  std::memcpy(static_cast<u8*>(data) + sizeof(used), state.data(), state.size());
  return true;
}

bool retro_unserialize(const void* data, size_t size)
{
  u64 used;
  if (g_machines > 1 || !wait_running() || size < sizeof(used))
    return false;
  std::memcpy(&used, data, sizeof(used));
  if (used > size - sizeof(used))
    return false;
  const GateOpen open;
  return State::LoadFromMemory(system_(), {static_cast<const u8*>(data) + sizeof(used), used});
}

void* retro_get_memory_data(unsigned)
{
  return nullptr;
}
size_t retro_get_memory_size(unsigned)
{
  return 0;
}
void retro_cheat_reset(void)
{
}
void retro_cheat_set(unsigned, bool, const char*)
{
}
unsigned retro_get_region(void)
{
  return RETRO_REGION_NTSC;
}

/* ---------------------------------------------------------------- the app's own calls (named retro_*: the only symbols
 * tools/build-dolphin.sh keeps global, as dolphin_retro_*) */

/* Settings > Graphics > Internal resolution, before the game loads: how many times the board's 640x480 */
void retro_triforce_render_scale(int scale)
{
  g_scale = static_cast<u32>(std::clamp(scale, 1, 4));
}

/* Called now and then while a cartridge is unpacked, with how far it is (0 to 1), to draw a frame; set before the game
 * loads */
void retro_triforce_loading(void (*frame)(float progress))
{
  DiscIO::TriforceCartridgeReader::SetProgress(frame);
}

/* Where the app's assets hold Dolphin's data, before the game loads: /app0 is gone once the app is out of its sandbox
 * (src/platform/plat_sdl.c, plat_asset_path) */
void retro_triforce_sys_dir(const char* path)
{
  g_sys_dir = path;
}

/* ---------------------------------------------------------------- linked machines (linked_machine.h) */

void retro_triforce_link(const struct triforce_machine* const* machines, unsigned count)
{
  count = std::min<unsigned>(count, TRIFORCE_MOST_MACHINES - 1);
  std::copy_n(machines, count, g_others.begin());
  g_machine = 0;
  g_machines = count + 1;
  g_server_path.clear();
}

void retro_triforce_server(const struct triforce_machine* server, const char* path)
{
  retro_triforce_link(&server, 1);
  g_server_path = path;
}

/* This copy of the core as one of the others, which the first drives */
const struct triforce_machine* retro_triforce_machine(void)
{
  static const triforce_machine machine = {
      .load =
          [](const triforce_setup* setup) {
            g_machine = setup->machine;
            g_machines = setup->machines;
            g_scale = setup->scale;
            g_hidden = setup->hidden;
            g_sys_dir = setup->sys_dir;
            input_state_cb = setup->input_state;
            retro_set_environment(setup->environment);
            return open_game(setup->path);
          },
      .start =
          [](const triforce_device* device) {
            if (!g_boot)
              return false;
            const Vulkan::Host::Callbacks callbacks = {device->get_instance_proc_addr, device->instance, device->gpu,
                                                       device->lock_queue, device->unlock_queue};
            if (!Vulkan::Host::ShareDevice(callbacks, {device->device, device->queue, device->queue_family}))
            {
              say("Vulkan: the first machine's device couldn't be shared");
              return false;
            }
            EMM::LeaveSignals();
            return start_game();
          },
      .stop = retro_unload_game,
      .read_pads =
          [] {
            if (g_started)
              before_field();
          },
      .field_begin = begin_field,
      .field_end = end_field,
      .field_arrivals = AMMediaboard::MeasureArrivals,
      .in_checks = in_checks,
      .take_frame =
          [](VkImage* image, uint32_t* width, uint32_t* height) {
            Vulkan::Host::Frame frame;
            if (!Vulkan::Host::TakeFrame(&frame))
              return false;
            *image = frame.image;
            *width = frame.width;
            *height = frame.height;
            tell_first_picture();
            return true;
          },
      .sound = take_sound,
      .account =
          [](bool finished) {
            if (!g_hidden)
              force_frame();
            after_fields(finished);
          },
      .take_fault = EMM::TakeFault,
  };
  return &machine;
}

/* the app's loading screen: from the boot until the game's first picture */
bool retro_triforce_booting(void)
{
  return g_started && !g_picture && !g_failed;
}
int retro_triforce_slowest_pictures(void)
{
  const int slowest = split() ? *std::min_element(g_pictures.begin(), g_pictures.begin() + g_machines) : -1;
  g_pictures.fill(0);
  return slowest;
}

bool retro_triforce_first_picture(void)
{
  return g_picture;
}

/* the game menu's Buttons page (src/ui/menu_screen.c) */
int retro_triforce_buttons_count(void)
{
  return static_cast<int>(g_controls.size());
}
const char* retro_triforce_button_name(int index)
{
  return index >= 0 && index < retro_triforce_buttons_count() ? g_controls[index].name : "";
}
int retro_triforce_button_get(int index)
{
  return index >= 0 && index < retro_triforce_buttons_count() ? g_map[index] : -1;
}
void retro_triforce_button_set(int index, int choice)
{
  if (index < 0 || index >= retro_triforce_buttons_count() || choice < 0 || choice > NONE)
    return;
  g_map[index] = choice;
  buttons_save();
}
void retro_triforce_buttons_reset(void)
{
  buttons_defaults();
  buttons_save();
}
}
#pragma GCC visibility pop
