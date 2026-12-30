// SystemStation - PCSX2X6's Namco System 246 and 256 as a libretro core (tools/build-pcsx2x6.sh; docs/SYSTEM246.md).
//
// The game is its dongle's dump, NM00004.ps2 or "NM00004 TEF1, Ver.D ....bin", as it is or gzipped (.bin.gz); its disc
// or hard disk image is the .chd, .iso or .img (or either as .gz) beside it that MediaFinder.h picks. PCSX2X6 starts games from an .acgame file, written here
// in the save folder:
//   <saves>/pcsx2x6/NM00004.acgame, NM00004/boot.elf (Proverb, the open boot loader for the arcade boards, from the
//   resources) and NM00004/sram.bin (the board's battery memory), memcards/NM00004.ps2 (the dongle, copied again at
//   each start: the board's own software writes to it, and the player's dump must stay as it is).
// The arcade (COH-H) BIOS is found by its contents in the system folder or in its pcsx2x6 folder.
//
// The emulator runs on threads of its own (the EE and IOP on one, the GS on another with the software renderer's
// workers) and is held at each vertical blank until retro_run asks for the next frame: the host paces it, and it
// stops when the host stops asking. The picture is the Vulkan renderer's on the host's GPU (VulkanHost.cpp), or the
// software renderer's through GSDeviceMemory.cpp; the sound is taken from the SPU2's stream.
//
// The controls: each game's switches take the buttons PCSX2X6 gives them (its binding tables), Select is a coin,
// L3 the Test switch, R3 Service.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FrameCosts.h"
#include "GSDeviceMemory.h"
#include "GunCalibration.h"
#include "IndexProgress.h"

#include "PipelineList.h"
#include "GameDatabase.h"
#include "MameDiscs.h"
#include "MediaFinder.h"
#include "Resampler.h"
#include "VulkanHost.h"
#include "R3000A.h"
#include "R5900.h"

#include "CDVD/zlib_indexed.h"

#include "Config.h"
#include "DEV9/ACJV.h"
#include "Host.h"
#include "Host/AudioStream.h"
#include "MTGS.h"
#include "Memory.h"
#include "SaveState.h"
#include "VMManager.h"
#include "common/Error.h"
#include "common/FileSystem.h"
#include "common/MemorySettingsInterface.h"
#include "common/Path.h"
#include "common/StringUtil.h"
#include "common/Timer.h"
#include "ps2/BiosTools.h"

#include "ImGui/ImGuiManager.h"
#include "Input/InputManager.h"

#include <libretro.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cctype>
#include <cstdarg>
#include <cstring>
#include <deque>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

#include <zlib.h>

static retro_environment_t environ_cb;
static retro_video_refresh_t video_cb;
static retro_audio_sample_batch_t audio_batch_cb;
static retro_input_poll_t input_poll_cb;
static retro_input_state_t input_state_cb;
static retro_log_printf_t log_cb;

static constexpr u32 SAMPLE_RATE = 48000;
static constexpr int MAX_WIDTH = 1024, MAX_HEIGHT = 1024;
static constexpr double FRAME_RATE = 60000.0 / 1001.0;

static MemorySettingsInterface s_settings;
static std::thread s_cpu_thread;

// ---------------------------------------------------------------- the emulator's threads and retro_run
enum class CoreState
{
	Idle,
	Starting,
	Running,
	Stopped
};

struct PadState
{
	u32 buttons = 0; // bits by RETRO_DEVICE_ID_JOYPAD_*
	s16 axis[4] = {}; // left x, left y, right x, right y
	s16 pedal[2] = {}; // how far L2 and R2 are pressed
	bool gun = false; // the frontend aims this controller at the picture
	bool off_screen = false;
	s16 aim[2] = {}; // where it points, across the picture
};

static std::mutex s_mutex;
static std::condition_variable s_cv;
static CoreState s_core_state = CoreState::Idle;
static u64 s_frames_wanted = 0; // by retro_run
static u64 s_frames_done = 0; // reached by the emulator
static bool s_stop = false;
static bool s_restart = false; // retro_reset: the board is switched off and on again
static std::deque<std::function<void()>> s_cpu_functions;
static PadState s_pads[2];
static std::atomic_bool s_gun[2]; // retro_set_controller_port_device: a light gun (or a touchscreen's pointer) in the port

static std::mutex s_picture_mutex;
static std::vector<u32> s_picture; // XRGB8888
static int s_picture_width = 640, s_picture_height = 448;
static bool s_picture_new = false;
static std::atomic<bool> s_picture_seen{false}; // one that isn't black
static bool s_vulkan = false; // the Vulkan renderer's pictures (VulkanHost.cpp), not s_picture

// for the host's loading card (retro_system246_loading)
static std::atomic<bool> s_indexing{false};
static std::atomic<float> s_index_fraction{0.0f}, s_index_seconds{0.0f};
static std::string s_index_file; // the zipped image being indexed
static std::atomic<bool> s_unloading{false};

static std::mutex s_audio_mutex;
static class LibretroAudioStream* s_audio = nullptr;

static void Say(retro_log_level level, const char* format, ...)
{
	char line[1024];
	std::va_list ap;
	va_start(ap, format);
	std::vsnprintf(line, sizeof(line), format, ap);
	va_end(ap);
	if (log_cb)
		log_cb(level, "pcsx2x6: %s\n", line);
	else
		std::fprintf(stderr, "pcsx2x6: %s\n", line);
}

static std::mutex s_message_mutex;
static std::string s_message;

static void Tell(const std::string& message) // to the player, from any thread
{
	Say(RETRO_LOG_INFO, "%s", message.c_str());
	std::lock_guard lock(s_message_mutex);
	s_message = message;
}

static void ShowMessage() // on the host's thread
{
	static std::string shown; // (the host may keep the pointer until the next one)
	{
		std::lock_guard lock(s_message_mutex);
		if (s_message.empty())
			return;
		shown = std::exchange(s_message, {});
	}
	retro_message msg = {shown.c_str(), 600};
	environ_cb(RETRO_ENVIRONMENT_SET_MESSAGE, &msg);
}

// ---------------------------------------------------------------- picture
void GSDeviceMemoryPresent(const u32* pixels, int width, int height, int pitch)
{
	std::lock_guard lock(s_picture_mutex);
	if (pixels)
	{
		width = std::min(width, MAX_WIDTH);
		height = std::min(height, MAX_HEIGHT);
		s_picture_width = width;
		s_picture_height = height;
		s_picture.resize(static_cast<size_t>(width) * height);
		for (int y = 0; y < height; y++)
		{
			const u32* src = pixels + static_cast<size_t>(y) * pitch;
			u32* dst = s_picture.data() + static_cast<size_t>(y) * width;
			for (int x = 0; x < width; x++)
				dst[x] = ((src[x] & 0xff) << 16) | (src[x] & 0xff00) | ((src[x] >> 16) & 0xff);
		}
	}
	else
	{
		s_picture.assign(static_cast<size_t>(s_picture_width) * s_picture_height, 0);
	}
	s_picture_new = true;
	for (size_t i = 0; !s_picture_seen && i < s_picture.size(); i += 7)
		s_picture_seen = (s_picture[i] & 0xf0f0f0) != 0;
}

bool VulkanHost::PictureSeen()
{
	return s_picture_seen;
}

void VulkanHost::CheckPicture(const u32* pixels, int width, int height, int pitch)
{
	bool seen = false;
	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
			seen |= (pixels[static_cast<size_t>(y) * pitch + x] & 0xf0f0f0) != 0;
	}
	if (seen)
		s_picture_seen = true;
}

// ---------------------------------------------------------------- sound
// The SPU2's stream, read by retro_run: only what is there, so that it never stretches or fills
class LibretroAudioStream final : public AudioStream
{
public:
	LibretroAudioStream(u32 sample_rate, const AudioStreamParameters& parameters)
		: AudioStream(sample_rate, parameters)
	{
		BaseInitialize(&StereoSampleReaderImpl, AudioSynchronizationMode::Disabled);
		std::lock_guard lock(s_audio_mutex);
		s_audio = this;
	}

	~LibretroAudioStream() override
	{
		std::lock_guard lock(s_audio_mutex);
		if (s_audio == this)
			s_audio = nullptr;
	}

	u32 Take(float* out, u32 max_frames)
	{
		const u32 frames = std::min(GetBufferedFramesRelaxed(), max_frames);
		if (frames)
			ReadFrames(out, frames);
		return frames;
	}
};

// (AudioStream::CreateNullStream, cores/pcsx2x6/patches)
std::unique_ptr<AudioStream> MakeLibretroAudioStream(u32 sample_rate)
{
	AudioStreamParameters parameters;
	parameters.expansion_mode = AudioExpansionMode::Disabled;
	parameters.buffer_ms = 200;
	return std::make_unique<LibretroAudioStream>(sample_rate, parameters);
}

static void SendAudio()
{
	static float samples[4096 * 2];
	static std::vector<float> sound;
	static std::vector<s16> out;
	static Resampler resampler;
	u32 frames = 0, rate = SAMPLE_RATE;
	{
		std::lock_guard lock(s_audio_mutex);
		if (s_audio)
		{
			frames = s_audio->Take(samples, 4096);
			rate = s_audio->GetSampleRate();
		}
	}
	if (!frames)
		return;
	resampler.SetRates(rate, SAMPLE_RATE);
	sound.clear();
	resampler.Run(samples, frames, &sound);
	out.resize(sound.size());
	for (size_t i = 0; i < sound.size(); i++)
		out[i] = static_cast<s16>(std::clamp(sound[i], -1.0f, 1.0f) * 32767.0f);
	if (!out.empty() && audio_batch_cb)
		audio_batch_cb(out.data(), out.size() / 2);
}

// ---------------------------------------------------------------- controls
static float PadValue(const PadState& pad, GenericInputBinding what)
{
	const auto button = [&pad](unsigned id) { return (pad.buttons >> id) & 1 ? 1.0f : 0.0f; };
	const auto axis = [&pad](int index, float sign) { return std::clamp(pad.axis[index] * sign / 32767.0f, 0.0f, 1.0f); };
	switch (what)
	{
		// the D-pad's directions are the left stick's too: the cabinet has one lever
		case GenericInputBinding::DPadUp: return std::max(button(RETRO_DEVICE_ID_JOYPAD_UP), axis(1, -1.0f));
		case GenericInputBinding::DPadDown: return std::max(button(RETRO_DEVICE_ID_JOYPAD_DOWN), axis(1, 1.0f));
		case GenericInputBinding::DPadLeft: return std::max(button(RETRO_DEVICE_ID_JOYPAD_LEFT), axis(0, -1.0f));
		case GenericInputBinding::DPadRight: return std::max(button(RETRO_DEVICE_ID_JOYPAD_RIGHT), axis(0, 1.0f));
		case GenericInputBinding::LeftStickUp: return axis(1, -1.0f);
		case GenericInputBinding::LeftStickDown: return axis(1, 1.0f);
		case GenericInputBinding::LeftStickLeft: return axis(0, -1.0f);
		case GenericInputBinding::LeftStickRight: return axis(0, 1.0f);
		case GenericInputBinding::RightStickUp: return axis(3, -1.0f);
		case GenericInputBinding::RightStickDown: return axis(3, 1.0f);
		case GenericInputBinding::RightStickLeft: return axis(2, -1.0f);
		case GenericInputBinding::RightStickRight: return axis(2, 1.0f);
		case GenericInputBinding::Cross: return button(RETRO_DEVICE_ID_JOYPAD_B);
		case GenericInputBinding::Circle: return button(RETRO_DEVICE_ID_JOYPAD_A);
		case GenericInputBinding::Square: return button(RETRO_DEVICE_ID_JOYPAD_Y);
		case GenericInputBinding::Triangle: return button(RETRO_DEVICE_ID_JOYPAD_X);
		case GenericInputBinding::L1: return button(RETRO_DEVICE_ID_JOYPAD_L);
		case GenericInputBinding::R1: return button(RETRO_DEVICE_ID_JOYPAD_R);
		case GenericInputBinding::L2: return button(RETRO_DEVICE_ID_JOYPAD_L2);
		case GenericInputBinding::R2: return button(RETRO_DEVICE_ID_JOYPAD_R2);
		case GenericInputBinding::Start: return button(RETRO_DEVICE_ID_JOYPAD_START);
		default: return 0.0f; // Select, L3 and R3 are the cabinet's (ApplyControls)
	}
}

static u16 SwitchMask(const PadState& pad, std::span<const InputBindingInfo> bindings)
{
	u16 mask = 0;
	for (const InputBindingInfo& bind : bindings)
	{
		if (PadValue(pad, bind.generic_mapping) > 0.5f)
			mask |= bind.bind_index;
	}
	return mask;
}

static u16 Wired(std::span<const InputBindingInfo> bindings)
{
	u16 mask = 0;
	for (const InputBindingInfo& bind : bindings)
		mask |= bind.bind_index;
	return mask;
}

static bool Held(const PadState& pad, unsigned id)
{
	return (pad.buttons >> id) & 1;
}

// How far a pedal is pressed: the trigger's travel, or all the way for a frontend that only says it is held
static float Pedal(const PadState& pad, int index)
{
	if (pad.pedal[index] > 0)
		return pad.pedal[index] / 32767.0f;
	return Held(pad, index ? RETRO_DEVICE_ID_JOYPAD_R2 : RETRO_DEVICE_ID_JOYPAD_L2) ? 1.0f : 0.0f;
}

// Where a controller points at the picture: 0 to 1 across and down, beyond them beside the screen. Without a light gun
// from the frontend, the left stick reaches the whole picture, as PCSX2X6's own does.
static void Aim(const PadState& pad, float* x, float* y)
{
	const s16* const at = pad.gun ? pad.aim : pad.axis;
	*x = (at[0] / 32767.0f + 1.0f) * 0.5f;
	*y = (at[1] / 32767.0f + 1.0f) * 0.5f;
	if (!pad.gun || !pad.off_screen)
		return;
	// the frontend's coordinates stop at the picture's edge: past the one it points nearest to
	static constexpr float BESIDE = 0.1f;
	float* const past = std::abs(at[0]) >= std::abs(at[1]) ? x : y;
	*past = *past < 0.5f ? -BESIDE : 1.0f + BESIDE;
}

// The light gun cabinets. R2 fires; L2 or Cross is the pedal, where there is one; Square shoots below the screen (a
// reload), and so does L2 without a pedal. Vampire Night wires both its guns to player 1's switches.
static void GunControls(const PadState (&pads)[2], u16 (&masks)[2])
{
	const GunMapping& gun = ACJV::GetGunMapping();
	const u16 wired = gun.pedal | gun.sensor | gun.p1_start | gun.p2_start | gun.p1_trigger | gun.p2_trigger | gun.link_2p;
	for (u32 player = 0; player < 2; player++)
	{
		const PadState& pad = pads[player];
		// the test menu's: the D-pad, and Circle for its Enter switch
		u16 menu = SwitchMask(pad, ACJV::GetButtonBindings()) & (JVS_BTN_UP | JVS_BTN_DOWN | JVS_BTN_LEFT | JVS_BTN_RIGHT);
		if (Held(pad, RETRO_DEVICE_ID_JOYPAD_A))
			menu |= JVS_BTN_1;
		masks[player] |= menu & ~wired;

		const u16 own_start = player ? gun.p2_start : gun.p1_start;
		if (Held(pad, RETRO_DEVICE_ID_JOYPAD_START))
			masks[own_start ? 0 : player] |= own_start ? own_start : JVS_BTN_START;
		const u16 own_trigger = player ? gun.p2_trigger : 0;
		if (Held(pad, RETRO_DEVICE_ID_JOYPAD_R2))
			masks[own_trigger ? 0 : player] |= own_trigger ? own_trigger : gun.p1_trigger;
		const bool left = Held(pad, RETRO_DEVICE_ID_JOYPAD_L2);
		if (left || Held(pad, RETRO_DEVICE_ID_JOYPAD_B))
			masks[player] |= gun.pedal;

		float x, y;
		Aim(pad, &x, &y);
		if (Held(pad, RETRO_DEVICE_ID_JOYPAD_Y) || (left && !gun.pedal))
			y = 1.1f;
		ACJV::SetGunAimSource(player, true);
		ACJV::SetGunRelativeAim(player, x, y);
	}
}

// The touchscreen cabinets: a touch is R2 (which the frontend also presses for a finger on the touchpad) or Cross
static void TouchControls(const PadState& pad)
{
	float x, y;
	Aim(pad, &x, &y);
	ACJV::SetTouchDisplayPosition(x, y);
	ACJV::SetTouchPressBound(true);
	ACJV::SetTouchPressed(Held(pad, RETRO_DEVICE_ID_JOYPAD_R2) || Held(pad, RETRO_DEVICE_ID_JOYPAD_B));
}

// Taiko's drums: each half of the controller is a stick's side of the drum. The face (Don) is on the buttons nearest
// the middle, the rim (Ka) on the others and the shoulders.
static void DrumControls(const PadState (&pads)[2])
{
	static constexpr u32 LEFT_FACE = 1u << RETRO_DEVICE_ID_JOYPAD_DOWN | 1u << RETRO_DEVICE_ID_JOYPAD_RIGHT;
	static constexpr u32 RIGHT_FACE = 1u << RETRO_DEVICE_ID_JOYPAD_B | 1u << RETRO_DEVICE_ID_JOYPAD_Y;
	static constexpr u32 LEFT_RIM = 1u << RETRO_DEVICE_ID_JOYPAD_UP | 1u << RETRO_DEVICE_ID_JOYPAD_LEFT |
	                                1u << RETRO_DEVICE_ID_JOYPAD_L | 1u << RETRO_DEVICE_ID_JOYPAD_L2;
	static constexpr u32 RIGHT_RIM = 1u << RETRO_DEVICE_ID_JOYPAD_X | 1u << RETRO_DEVICE_ID_JOYPAD_A |
	                                 1u << RETRO_DEVICE_ID_JOYPAD_R | 1u << RETRO_DEVICE_ID_JOYPAD_R2;
	static constexpr u32 SENSORS[4] = {LEFT_FACE, RIGHT_FACE, LEFT_RIM, RIGHT_RIM}; // GetDrumBindings' order, each player's
	const std::span<const InputBindingInfo> drums = ACJV::GetDrumBindings();
	for (size_t i = 0; i < drums.size() && i < 8; i++)
		ACJV::SetDrumHit(drums[i].bind_index, (pads[i / 4].buttons & SENSORS[i % 4]) != 0);
}

static bool s_state_loaded = false; // since the last frame (the CPU thread's)

static void ApplyControls(const PadState (&pads)[2]) // on the CPU thread, before each frame
{
	static u32 before[2];
	static constexpr u16 LEVER = JVS_BTN_UP | JVS_BTN_DOWN | JVS_BTN_LEFT | JVS_BTN_RIGHT | JVS_BTN_START;
	const JVS_MODE mode = ACJV::GetMode();
	const std::span<const InputBindingInfo> own = (mode == JVS_MODE::FIGHTING) ? ACJV::GetFightingButtons() :
	                                              (mode == JVS_MODE::DRIVE)    ? ACJV::GetRacingButtons() :
	                                                                             ACJV::GetStandardButtons();
	u16 masks[2] = {};
	u16 kept = 0; // PCSX2X6's own to set: whether a gun sees the screen
	if (mode == JVS_MODE::LIGHTGUN)
	{
		kept = ACJV::GetGunMapping().sensor;
		GunControls(pads, masks);
		if (ACJV::GetGunMapping().board == GunBoardModel::TwoTierTC3)
			GunCalibration::Update(s_state_loaded);
		else if (ACJV::GetGunMapping().board == GunBoardModel::CameraVN)
			GunCalibration::UpdateCamera(s_state_loaded);
		s_state_loaded = false;
	}
	else if (mode == JVS_MODE::TWINSTICK)
	{
		masks[0] = SwitchMask(pads[0], ACJV::GetTwinstickBindings());
	}
	else
	{
		for (u32 player = 0; player < 2; player++)
		{
			const u16 general = SwitchMask(pads[player], ACJV::GetButtonBindings());
			if (mode == JVS_MODE::DRUM || mode == JVS_MODE::TOUCH)
				masks[player] = general & (LEVER | JVS_BTN_1); // the test menu's (Square: its Enter switch)
			else if (mode == JVS_MODE::DRIVE) // the left stick is the wheel, never the lever (Battle Gear 3's Right is a gear)
				masks[player] = (general & (JVS_BTN_UP | JVS_BTN_DOWN | JVS_BTN_START) & ~Wired(own)) | SwitchMask(pads[player], own);
			else
				masks[player] = own.empty() ? general : ((general & LEVER) | SwitchMask(pads[player], own));
		}
	}

	for (u32 player = 0; player < 2; player++)
	{
		const PadState& pad = pads[player];
		const u32 pressed = pad.buttons & ~before[player];
		before[player] = pad.buttons;
		if (Held(pad, RETRO_DEVICE_ID_JOYPAD_R3))
			masks[player] |= JVS_BTN_SERVICE;
		ACJV::SetButtonState(player, masks[player] & ~kept, true);
		ACJV::SetButtonState(player, static_cast<u16>(~masks[player] & ~kept), false);

		if ((pressed >> RETRO_DEVICE_ID_JOYPAD_SELECT) & 1)
			ACJV::InsertCoin(player);
		if (player == 0 && ((pressed >> RETRO_DEVICE_ID_JOYPAD_L3) & 1))
			ACJV::ToggleDIPSwitchState(0); // the Test switch stays where it is put, as on the board
	}

	if (mode == JVS_MODE::DRIVE)
	{
		for (const InputBindingInfo& bind : ACJV::GetWheelBindings())
		{
			const bool gas = bind.generic_mapping == GenericInputBinding::R2, brake = bind.generic_mapping == GenericInputBinding::L2;
			ACJV::SetWheelAxis(bind.bind_index, (gas || brake) ? Pedal(pads[0], gas) : PadValue(pads[0], bind.generic_mapping));
		}
	}
	else if (mode == JVS_MODE::DRUM)
	{
		DrumControls(pads);
	}
	else if (mode == JVS_MODE::TOUCH)
	{
		TouchControls(pads[0]);
	}
}

static void ReadPads()
{
	PadState pads[2];
	if (input_poll_cb)
		input_poll_cb();
	if (input_state_cb)
	{
		for (unsigned port = 0; port < 2; port++)
		{
			for (unsigned id = 0; id <= RETRO_DEVICE_ID_JOYPAD_R3; id++)
			{
				if (input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, id))
					pads[port].buttons |= 1u << id;
			}
			for (unsigned i = 0; i < 4; i++)
				pads[port].axis[i] = input_state_cb(port, RETRO_DEVICE_ANALOG, i / 2, i % 2);
			pads[port].pedal[0] = input_state_cb(port, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_BUTTON, RETRO_DEVICE_ID_JOYPAD_L2);
			pads[port].pedal[1] = input_state_cb(port, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_BUTTON, RETRO_DEVICE_ID_JOYPAD_R2);
			pads[port].gun = s_gun[port];
			if (pads[port].gun)
			{
				pads[port].aim[0] = input_state_cb(port, RETRO_DEVICE_LIGHTGUN, 0, RETRO_DEVICE_ID_LIGHTGUN_SCREEN_X);
				pads[port].aim[1] = input_state_cb(port, RETRO_DEVICE_LIGHTGUN, 0, RETRO_DEVICE_ID_LIGHTGUN_SCREEN_Y);
				pads[port].off_screen = input_state_cb(port, RETRO_DEVICE_LIGHTGUN, 0, RETRO_DEVICE_ID_LIGHTGUN_IS_OFFSCREEN) != 0;
			}
		}
	}
	std::lock_guard lock(s_mutex);
	std::copy(std::begin(pads), std::end(pads), std::begin(s_pads));
}

// ---------------------------------------------------------------- what PCSX2X6 asks of its host
void Host::ReportInfoAsync(const std::string_view title, const std::string_view message)
{
	Say(RETRO_LOG_INFO, "%.*s: %.*s", static_cast<int>(title.size()), title.data(), static_cast<int>(message.size()), message.data());
}

void Host::ReportErrorAsync(const std::string_view title, const std::string_view message)
{
	Tell(std::string(message.empty() ? title : message));
}

std::optional<WindowInfo> Host::GetTopLevelWindowInfo()
{
	return AcquireRenderWindow(false);
}

std::optional<WindowInfo> Host::AcquireRenderWindow(bool)
{
	WindowInfo wi;
	wi.type = WindowInfo::Type::Surfaceless;
	wi.surface_width = 640;
	wi.surface_height = 480;
	return wi;
}

void Host::RunOnGSThread(std::function<void()> function)
{
	MTGS::RunOnGSThread(std::move(function));
}

void Host::RunOnCPUThread(std::function<void()> function, bool block)
{
	if (std::this_thread::get_id() == s_cpu_thread.get_id())
	{
		function();
		return;
	}
	std::shared_ptr<std::atomic_bool> done = std::make_shared<std::atomic_bool>(false);
	std::unique_lock lock(s_mutex);
	s_cpu_functions.push_back([function = std::move(function), done]() {
		function();
		*done = true;
	});
	s_cv.notify_all();
	if (block)
		s_cv.wait(lock, [&done]() { return done->load() || s_core_state == CoreState::Stopped; });
}

void Host::RequestVMShutdown(bool, bool, bool)
{
	std::lock_guard lock(s_mutex);
	s_stop = true;
	s_cv.notify_all();
}

static std::string s_state_waiting; // a save state to load once the board runs (a game resumed from the shelf)
static bool LoadStateNow(const std::string& path);

// Once each frame, on the CPU thread: the frame is done, and the next waits for retro_run
void Host::PumpMessagesOnCPUThread()
{
	PadState pads[2];
	bool stop;
	{
		std::unique_lock lock(s_mutex);
		s_frames_done++;
		s_cv.notify_all();
		for (;;)
		{
			while (!s_cpu_functions.empty())
			{
				const std::function<void()> function = std::move(s_cpu_functions.front());
				s_cpu_functions.pop_front();
				lock.unlock();
				function();
				lock.lock();
				s_cv.notify_all();
			}
			if (s_stop || s_restart || s_frames_done < s_frames_wanted)
				break;
			s_cv.wait(lock);
		}
		if (!s_state_waiting.empty() && !s_stop && !s_restart)
		{
			const std::string path = std::exchange(s_state_waiting, {});
			lock.unlock();
			LoadStateNow(path);
			lock.lock();
		}
		stop = s_stop || s_restart;
		std::copy(std::begin(s_pads), std::end(s_pads), std::begin(pads));
	}
	if (stop)
		VMManager::SetState(VMState::Stopping);
	else
		ApplyControls(pads);
}

// ---------------------------------------------------------------- starting a game
static std::string s_system_dir, s_save_dir, s_assets_dir;
static std::vector<std::string> s_game_folders; // the host's (retro_system246_folders)

// Whether a disc image is one of the damaged dumps that go around of some of these CDs: each 2048-byte sector is a CD
// sector's 8-byte subheader and the data without its last 8 bytes, which are nowhere in the file. (PCSX2X6 finds them too, but
// only once the board is on.)
static bool IsDamaged(const std::string& image)
{
	if (!StringUtil::EndsWithNoCase(image, ".iso") && !StringUtil::EndsWithNoCase(image, ".iso.gz"))
		return false;
	const gzFile in = gzopen(image.c_str(), "rb"); // (reads a file that isn't gzipped as it is)
	if (!in)
		return false;
	std::vector<u8> start(17 * 2048);
	const bool read = gzread(in, start.data(), static_cast<unsigned>(start.size())) == static_cast<int>(start.size());
	gzclose(in);
	static constexpr char VOLUME[] = "\x01" "CD001"; // what the disc's 17th sector begins with
	return read && std::memcmp(&start[16 * 2048], VOLUME, 6) != 0 && std::memcmp(&start[16 * 2048 + 8], VOLUME, 6) == 0;
}

// The game's disc or hard disk image beside its dongle. damaged: the name of one that can't be played, when there is no other
static std::string FindMedia(const std::string& dongle, std::string* damaged)
{
	FileSystem::FindResultsArray results;
	FileSystem::FindFiles(std::string(Path::GetDirectory(dongle)).c_str(), "*", FILESYSTEM_FIND_FILES, &results);
	std::vector<std::string> names;
	for (const FILESYSTEM_FIND_DATA& file : results)
		names.emplace_back(Path::GetFileName(file.FileName));
	// a CD named by its title goes first: the images some sets have of these CDs, named by number, are damaged
	const std::string_view name = Path::GetFileName(dongle);
	EmuFolders::Resources = s_assets_dir; // GameIndex.yaml's
	const GameDatabaseSchema::GameEntry* const game = GameDatabase::findGame(MediaFinder::GameNumber(name));
	const int titled = game ? MediaFinder::FindByTitle(name, game->name, names) : -1;
	int found = (titled >= 0 && game->arcade.media == "CD") ? titled : MediaFinder::Find(name, names);
	if (found < 0)
		found = titled;
	while (found >= 0 && IsDamaged(results[found].FileName)) // the next best one, then
	{
		Say(RETRO_LOG_WARN, "%s is a damaged dump: not used", results[found].FileName.c_str());
		*damaged = std::exchange(names[found], {});
		found = MediaFinder::Find(name, names);
		if (found < 0 && game)
			found = MediaFinder::FindByTitle(name, game->name, names);
	}
	if (found < 0)
		return {};
	const std::string& media = results[found].FileName;
	if (!StringUtil::EndsWithNoCase(media, ".cue"))
		return media;
	// the .bin a .cue names: PCSX2X6 finds the data in its raw sectors
	const std::optional<std::string> cue = FileSystem::ReadFileToString(media.c_str());
	const std::string track = cue.has_value() ? MediaFinder::CueFile(cue.value()) : std::string();
	const std::string path = Path::Combine(Path::GetDirectory(media), Path::GetFileName(track));
	if (track.empty() || !FileSystem::FileExists(path.c_str()))
	{
		Say(RETRO_LOG_ERROR, "%s: the .bin it names isn't beside it", media.c_str());
		return {};
	}
	return path;
}

// MAME's CHD of the game's disc or hard disk, beside the dongle or in the host's folders of games and CHDs
static std::string FindMameDisc(const std::string& dongle)
{
	std::vector<std::string> folders = {std::string(Path::GetDirectory(dongle))};
	for (const std::string& folder : s_game_folders)
	{
		folders.push_back(folder);
		folders.push_back(Path::Combine(folder, "chds"));
	}
	std::erase_if(folders, [](const std::string& folder) { return !FileSystem::DirectoryExists(folder.c_str()); });
	for (const std::string& disc : MameDiscs::Paths(Path::GetFileName(dongle)))
	{
		for (const std::string& folder : folders)
		{
			std::string path = Path::Combine(folder, disc);
			if (FileSystem::FileExists(path.c_str()))
				return path;
		}
	}
	return {};
}

// The arcade BIOS to start with: a System 246's or 256's by its own name, the larger dumps first, then by file name. The
// early boards' (COH-H31000, which names no system) only when there is no other: games crash on it as they start.
// not_256: for a game that stops on a System 256's ("RACK ERROR!!"): *only_256 is set when the folder has nothing else.
static std::string FindBios(bool not_256, bool* only_256)
{
	std::string early;
	*only_256 = false;
	for (const std::string& folder : {Path::Combine(s_system_dir, "pcsx2x6"), s_system_dir})
	{
		FileSystem::FindResultsArray results;
		if (!FileSystem::FindFiles(folder.c_str(), "*", FILESYSTEM_FIND_FILES, &results))
			continue;
		std::sort(results.begin(), results.end(), [](const FILESYSTEM_FIND_DATA& a, const FILESYSTEM_FIND_DATA& b) {
			return a.Size != b.Size ? a.Size > b.Size : a.FileName < b.FileName;
		});
		for (const FILESYSTEM_FIND_DATA& file : results)
		{
			u32 version, region;
			std::string description, zone;
			if (file.Size < 2 * _1mb || file.Size > 8 * _1mb || !IsBIOS(file.FileName.c_str(), version, description, region, zone))
				continue;
			Say(RETRO_LOG_INFO, "BIOS %s: %s", file.FileName.c_str(), description.c_str());
			if (!zone.starts_with("COH-H") && description.find("COH-H") == std::string::npos)
				continue;
			if (not_256 && description.find("System 256") != std::string::npos)
			{
				*only_256 = true;
				continue;
			}
			if (description.find("System") != std::string::npos)
			{
				*only_256 = false;
				return file.FileName;
			}
			if (early.empty())
				early = file.FileName;
		}
	}
	if (!early.empty())
		*only_256 = false;
	return early;
}

// The dongle's dump, unzipped if it is a .gz (gzread reads both), as the memory card the board writes to
static bool CopyDongle(const std::string& from, const std::string& to)
{
	static constexpr size_t MAX_SIZE = 64 * _1mb; // the largest PS2 memory card PCSX2 takes
	const gzFile in = gzopen(from.c_str(), "rb");
	if (!in)
		return false;
	std::vector<u8> data;
	u8 block[65536];
	int got;
	while ((got = gzread(in, block, sizeof(block))) > 0 && data.size() <= MAX_SIZE)
		data.insert(data.end(), block, block + got);
	const bool whole = (gzclose(in) == Z_OK && got == 0 && !data.empty());
	return whole && FileSystem::WriteBinaryFile(to.c_str(), data.data(), data.size());
}

static bool WriteGame(const std::string& dongle, std::string* acgame, std::string* error)
{
	const std::string number = MediaFinder::GameNumber(Path::GetFileName(dongle));
	if (number.empty())
	{
		*error = "The file's name must start with the game's number, such as NM00004.";
		return false;
	}
	std::string damaged;
	std::string media = FindMedia(dongle, &damaged);
	if (media.empty())
	{
		media = FindMameDisc(dongle);
		if (!media.empty())
			Say(RETRO_LOG_INFO, "%s: MAME's CHD is played instead", damaged.empty() ? "no image beside the dongle" : "its image is damaged");
	}
	if (media.empty())
	{
		const std::vector<std::string> mame = MameDiscs::Paths(Path::GetFileName(dongle));
		const std::string other = mame.empty() ? std::string() : "\nMAME's CHD would do too, in any of your games folders: " + mame.front();
		if (!damaged.empty())
			*error = "This game's disc image is damaged: part of every sector is missing from the file. The game needs a good copy of it.\n" + damaged + other;
		else
			*error = number + ": its disc or hard disk image (.chd, .cue with its .bin, .iso or .img, or either as .gz) isn't beside the dongle's file." + other;
		return false;
	}
	Say(RETRO_LOG_INFO, "dongle %s, disc %s", dongle.c_str(), media.c_str());
	const std::string root = Path::Combine(s_save_dir, "pcsx2x6");
	const std::string folder = Path::Combine(root, number);
	const std::string cards = Path::Combine(root, "memcards");
	const std::string boot = Path::Combine(s_assets_dir, "boot/" + number + "/boot.elf");
	if (!FileSystem::EnsureDirectoryExists(folder.c_str(), true) || !FileSystem::EnsureDirectoryExists(cards.c_str(), true))
	{
		*error = "Can't write to the save folder " + root + ".";
		return false;
	}
	if (!CopyDongle(dongle, Path::Combine(cards, number + ".ps2")))
	{
		*error = "Can't read the dongle's file, or copy it to " + cards + ".";
		return false;
	}
	if (!FileSystem::CopyFilePath(boot.c_str(), Path::Combine(folder, "boot.elf").c_str(), true))
	{
		*error = number + " has no boot loader: " + boot + " is missing.";
		return false;
	}
	if (StringUtil::EndsWithNoCase(media, ".gz"))
	{
		// PCSX2 reads a gzipped image through an index, made once; named by the size too, for a file replaced by another
		const std::string indexes = Path::Combine(root, "gzindex");
		FileSystem::EnsureDirectoryExists(indexes.c_str(), true);
		const std::string prefix = std::to_string(FileSystem::GetPathFileSize(media.c_str())) + "-";
		s_settings.SetStringValue("EmuCore", "GzipIsoIndexTemplate", Path::Combine(indexes, prefix + "$(f).pindex").c_str());
		const std::string index = Path::Combine(indexes, prefix + std::string(Path::GetFileName(media)) + ".pindex");
		if (!FileSystem::FileExists(index.c_str()))
		{
			Say(RETRO_LOG_INFO, "reading the zipped image to index it, once: %s", media.c_str());
			s_index_file = media;
			GzipIndexProgress = [](s64 done, s64 unzipped) {
				static IndexProgress progress;
				if (!s_indexing)
					progress.Open(s_index_file, FileSystem::GetPathFileSize(s_index_file.c_str())); // (here, for it reads the file, and not on the host's thread)
				progress.Read(done, unzipped);
				s_index_fraction = static_cast<float>(progress.Fraction());
				s_index_seconds = static_cast<float>(progress.SecondsLeft());
				s_indexing = true;
				return !s_unloading;
			};
		}
	}
	PipelineList::SetFiles(Path::Combine(root, "cache/pipelines-" + number + ".bin"),
		Path::Combine(s_assets_dir, "pipelines/" + number + ".bin"));

	*acgame = Path::Combine(root, number + ".acgame");
	const std::string text = "[game]\ngameid=" + number + "\n\n[data]\nelf=boot.elf\ndongle=" + number + ".ps2\nmediasrc=" + media + "\n";
	if (!FileSystem::WriteStringToFile(acgame->c_str(), text))
	{
		*error = "Can't write " + *acgame + ".";
		return false;
	}
	return true;
}

// The host's options. pcsx2x6_renderer: "vulkan" or "software"; pcsx2x6_resolution: how many times the PS2's own, "1x"
// to "8x" (Vulkan's)
static std::string Option(const char* key, const char* otherwise)
{
	retro_variable variable = {key, nullptr};
	return (environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &variable) && variable.value) ? variable.value : otherwise;
}

static float ResolutionOption()
{
	return static_cast<float>(std::clamp(std::atoi(Option("pcsx2x6_resolution", "1x").c_str()), 1, 8));
}

static bool Configure(const std::string& bios, std::string* error)
{
	const std::string root = Path::Combine(s_save_dir, "pcsx2x6");
	EmuFolders::AppRoot = s_assets_dir;
	EmuFolders::Resources = s_assets_dir;
	EmuFolders::DataRoot = root;
	EmuFolders::Settings = root;

	const char* unsupported = nullptr;
	if (!VMManager::PerformEarlyHardwareChecks(&unsupported))
	{
		*error = unsupported ? unsupported : "This CPU can't run PCSX2X6.";
		return false;
	}

	// the font its own messages are measured with (they aren't drawn)
	const std::string font = Path::Combine(s_assets_dir, "fonts/Roboto-Regular.ttf");
	static std::optional<std::vector<u8>> font_data;
	font_data = FileSystem::ReadBinaryFile(font.c_str());
	if (!font_data.has_value())
	{
		*error = "PCSX2X6's files are missing: " + font;
		return false;
	}
	ImGuiManager::FontInfo info{};
	info.data = std::span<const u8>(font_data->data(), font_data->size());
	ImGuiManager::SetFonts({info});

	MemorySettingsInterface& si = s_settings;
	Host::Internal::SetBaseSettingsLayer(&si);

	si.SetStringValue("Folders", "Bios", std::string(Path::GetDirectory(bios)).c_str());
	si.SetStringValue("Filenames", "BIOS", std::string(Path::GetFileName(bios)).c_str());
	si.SetStringValue("Folders", "MemoryCards", Path::Combine(root, "memcards").c_str());
	si.SetBoolValue("MemoryCards", "Slot1_Enable", true);
	si.SetBoolValue("MemoryCards", "Slot2_Enable", true);

	si.SetIntValue("EmuCore/GS", "Renderer", static_cast<int>(s_vulkan ? GSRendererType::VK : GSRendererType::SW));
	si.SetFloatValue("EmuCore/GS", "upscale_multiplier", ResolutionOption());
	// High: below it Tekken 4's beach is too light (compared with the software renderer's)
	si.SetIntValue("EmuCore/GS", "accurate_blending_unit", static_cast<int>(AccBlendLevel::High));
	si.SetBoolValue("EmuCore/GS", "SkipDuplicateFrames", false);
	si.SetIntValue("EmuCore/GS", "OsdMessagesPos", 0);
	si.SetIntValue("EmuCore/GS", "OsdPerformancePos", 0);
	const unsigned cores = std::thread::hardware_concurrency();
	si.SetIntValue("EmuCore/GS", "extrathreads", std::clamp<int>(static_cast<int>(cores) - 3, 2, 6));

	si.SetStringValue("SPU2/Output", "Backend", "Null"); // MakeLibretroAudioStream's
	si.SetStringValue("SPU2/Output", "SyncMode", "Disabled");
	si.SetIntValue("SPU2/Output", "StandardVolume", 100);
	si.SetIntValue("SPU2/Output", "FastForwardVolume", 100);

	si.SetBoolValue("EmuCore", "EnableDiscordPresence", false);
	si.SetBoolValue("EmuCore", "InhibitScreensaver", false);
	si.SetBoolValue("InputSources", "SDL", false);
	si.ClearSection("Hotkeys");
	si.SetBoolValue("Logging", "EnableSystemConsole", std::getenv("PCSX2X6_CONSOLE") != nullptr);
	si.SetBoolValue("Logging", "EnableFileLogging", true); // <saves>/pcsx2x6/logs/emulog.txt
	VMManager::Internal::LoadStartupSettings();
	return true;
}

static void SetCoreState(CoreState state)
{
	std::lock_guard lock(s_mutex);
	s_core_state = state;
	s_cv.notify_all();
}

#if defined(__PROSPERO__) || defined(PCSX2X6_PS5_LAYOUT)
// Fastmem maps the board's 128 MB at five addresses, 16 KiB at a time: 40960 mappings, which nothing says a PS5 allows
static void TryFastmem()
{
	const auto start = std::chrono::steady_clock::now();
	const bool all = vtlb_TryFastmem(Ps2MemSize::TotalRam, 5);
	const int ms = static_cast<int>(
		std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
	if (all)
		Say(RETRO_LOG_INFO, "fastmem's mappings can be made (%d ms)", ms);
	else
		Say(RETRO_LOG_WARN, "fastmem's mappings were refused (%d ms): running without it, slower", ms);
	s_settings.SetBoolValue("EmuCore/CPU/Recompiler", "EnableFastmem", all);
}
#endif

static void CPUThreadMain(std::string acgame)
{
	if (VMManager::Internal::CPUThreadInitialize())
	{
#if defined(__PROSPERO__) || defined(PCSX2X6_PS5_LAYOUT)
		TryFastmem();
#endif
		VMManager::ApplySettings();
		// (PCSX2's own reset, VMManager::Reset, leaves parts of the board as they were: Tekken 4 stopped it on a FIFO a
		// moment later. The board is switched off and on instead.)
		bool again = true;
		while (std::exchange(again, false))
		{
			VMBootParameters params;
			params.filename = acgame;
			params.start_unlimited = true; // retro_run is the clock
			Error error;
			if (VMManager::Initialize(params, &error) != VMBootResult::StartupSuccess)
			{
				Tell("The game can't start: " + error.GetDescription());
				break;
			}
			SetCoreState(CoreState::Running);
			VMManager::SetState(VMState::Running);
			for (;;)
			{
				const VMState state = VMManager::GetState();
				if (state == VMState::Stopping || state == VMState::Shutdown)
					break;
				if (state == VMState::Paused) // it does so by itself only when the board's program has crashed
				{
					Tell("The game crashed. PCSX2X6's log, logs/emulog.txt in its save folder, says where.");
					break;
				}
				VMManager::Execute();
			}
			VMManager::Shutdown(false);

			std::scoped_lock lock(s_mutex, s_picture_mutex);
			if (s_restart && !s_stop)
			{
				Say(RETRO_LOG_INFO, "the board is switched off and on");
				again = true;
				s_core_state = CoreState::Starting;
				s_frames_done = s_frames_wanted = 0;
				s_picture.clear();
				s_picture_seen = false;
			}
			s_restart = false;
		}
	}
	else
	{
		Tell("PCSX2X6 couldn't reserve the memory it needs.");
	}
	VMManager::Internal::CPUThreadShutdown();
	SetCoreState(CoreState::Stopped);
}

// ---------------------------------------------------------------- libretro
RETRO_API unsigned retro_api_version(void) { return RETRO_API_VERSION; }

RETRO_API void retro_set_environment(retro_environment_t cb)
{
	environ_cb = cb;
	retro_log_callback log;
	if (cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log))
		log_cb = log.log;
}

RETRO_API void retro_set_video_refresh(retro_video_refresh_t cb) { video_cb = cb; }
RETRO_API void retro_set_audio_sample(retro_audio_sample_t) {}
RETRO_API void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audio_batch_cb = cb; }
RETRO_API void retro_set_input_poll(retro_input_poll_t cb) { input_poll_cb = cb; }
RETRO_API void retro_set_input_state(retro_input_state_t cb) { input_state_cb = cb; }
RETRO_API void retro_set_controller_port_device(unsigned port, unsigned device)
{
	if (port < 2)
		s_gun[port] = (device & RETRO_DEVICE_MASK) == RETRO_DEVICE_LIGHTGUN;
}
RETRO_API void retro_init(void) {}

RETRO_API void retro_get_system_info(retro_system_info* info)
{
	std::memset(info, 0, sizeof(*info));
	info->library_name = "PCSX2X6";
	info->library_version = "0.4.2";
	info->valid_extensions = "ps2|bin|gz";
	info->need_fullpath = true;
	info->block_extract = true;
}

RETRO_API void retro_get_system_av_info(retro_system_av_info* info)
{
	std::memset(info, 0, sizeof(*info));
	info->geometry.base_width = 640;
	info->geometry.base_height = 448;
	info->geometry.max_width = MAX_WIDTH;
	info->geometry.max_height = MAX_HEIGHT;
	info->geometry.aspect_ratio = 4.0f / 3.0f;
	info->timing.fps = FRAME_RATE;
	info->timing.sample_rate = SAMPLE_RATE;
}

static std::string s_acgame;

static void StopBoard()
{
	s_unloading = true;
	Host::RequestVMShutdown(false, false, false);
	if (s_cpu_thread.joinable())
		s_cpu_thread.join();
}

// The host's Vulkan is ready, and the device made on it (VulkanHost.cpp's negotiation)
static void ContextReset()
{
	const retro_hw_render_interface_vulkan* vulkan = nullptr;
	if (!environ_cb(RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE, &vulkan) || !vulkan || s_cpu_thread.joinable())
	{
		Tell("The game can't start: the host's Vulkan isn't there.");
		SetCoreState(CoreState::Stopped);
		return;
	}
	VulkanHost::SetInterface(vulkan);
	s_cpu_thread = std::thread(CPUThreadMain, s_acgame);
}

static void ContextDestroy()
{
	StopBoard();
	VulkanHost::Destroy();
}

RETRO_API bool retro_load_game(const retro_game_info* game)
{
	if (!game || !game->path || s_core_state != CoreState::Idle)
		return false;
	const char* folder = nullptr;
	if (environ_cb(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &folder) && folder)
		s_system_dir = folder;
	folder = nullptr;
	if (environ_cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &folder) && folder)
		s_save_dir = folder;
	folder = nullptr;
	if (environ_cb(RETRO_ENVIRONMENT_GET_CORE_ASSETS_DIRECTORY, &folder) && folder && *folder)
		s_assets_dir = folder;
	else
		s_assets_dir = Path::Combine(s_system_dir, "pcsx2x6/resources");

	retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
	if (!environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format))
		return false;

	s_vulkan = false;
	if (Option("pcsx2x6_renderer", "vulkan") != "software")
	{
		static retro_hw_render_callback hw;
		hw = {};
		hw.context_type = RETRO_HW_CONTEXT_VULKAN;
		hw.version_major = VK_API_VERSION_1_1;
		hw.context_reset = ContextReset;
		hw.context_destroy = ContextDestroy;
		s_vulkan = environ_cb(RETRO_ENVIRONMENT_SET_HW_RENDER, &hw) &&
		           environ_cb(RETRO_ENVIRONMENT_SET_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE,
					   const_cast<retro_hw_render_context_negotiation_interface_vulkan*>(VulkanHost::GetNegotiation()));
		if (!s_vulkan)
			Say(RETRO_LOG_WARN, "the host has no Vulkan for the core: drawing on the CPU");
	}

	std::string error, acgame;
	// Battle Gear 3 and Battle Gear 3 Tuned
	const std::string_view file = Path::GetFileName(game->path);
	bool only_256;
	const std::string bios = FindBios(file.starts_with("NM00010") || file.starts_with("NM00015"), &only_256);
	if (only_256)
		error = "This game doesn't run with a System 256 BIOS. Put a System 246 board's BIOS in " + s_system_dir + " too: the app picks the right one for each game.";
	else if (bios.empty())
		error = "No arcade BIOS (COH-H) in " + s_system_dir + ".";
	VMManager::SetDefaultSettings(s_settings, true, true, true, true, true);
	if (!error.empty() || !WriteGame(game->path, &acgame, &error) || !Configure(bios, &error))
	{
		Tell(error);
		ShowMessage();
		return false;
	}
	g_assertion_listener = [](const char* message) { Say(RETRO_LOG_ERROR, "stopped: %s", message); };
	s_core_state = CoreState::Starting;
	s_acgame = std::move(acgame);
	if (!s_vulkan) // (with Vulkan the GPU comes first: ContextReset)
		s_cpu_thread = std::thread(CPUThreadMain, s_acgame);
	return true;
}

// Where the board's two processors are, for the log and a crash report. Read from other threads, as they run: a report
// is only a sample. (A recompiled block writes its counter at its end, so "in" is close, not exact.)
static void DescribeBoard(char* text, size_t size)
{
	std::snprintf(text, size, "frame %llu (asked for %llu), EE at %08x cycle %llu, IOP at %08x cycle %llu, picture %s",
		static_cast<unsigned long long>(s_frames_done), static_cast<unsigned long long>(s_frames_wanted), cpuRegs.pc,
		static_cast<unsigned long long>(cpuRegs.cycle), psxRegs.pc, static_cast<unsigned long long>(psxRegs.cycle),
		s_picture_seen ? "seen" : "not yet");
}

// SystemStation's own: for the app's crash report, which part of the emulator's memory an address is in ("" when in none)
// and where the board is. No locks and no allocation: a thread has just crashed.
extern "C" RETRO_API void retro_system246_describe(const void* address, char* place, size_t place_size, char* board, size_t board_size)
{
	using namespace HostMemoryMap;
	static constexpr struct
	{
		const char* name;
		u32 offset, size;
		bool code;
	} areas[] = {
		{"EE memory", EEmemOffset, EEmemSize, false},
		{"IOP memory", IOPmemOffset, IOPmemSize, false},
		{"VU memory", VUmemOffset, VUmemSize, false},
		{"address tables", VTLBVirtualMapOffset, VTLBVirtualMapSize + VTLBAddressMapSize, false},
		{"EE code", EErecOffset, EErecSize, true},
		{"IOP code", IOPrecOffset, IOPrecSize, true},
		{"VIF0 code", VIF0recOffset, VIF0recSize, true},
		{"VIF1 code", VIF1recOffset, VIF1recSize, true},
		{"VU0 code", mVU0recOffset, mVU0recSize, true},
		{"VU1 code", mVU1recOffset, mVU1recSize, true},
		{"VIF unpack code", VIFUnpackRecOffset, VIFUnpackRecSize, true},
		{"GS code", SWrecOffset, SWrecSize, true},
	};
	*place = 0;
	const uptr at = reinterpret_cast<uptr>(address);
	const uptr data = reinterpret_cast<uptr>(SysMemory::GetDataPtr(0)), code = reinterpret_cast<uptr>(SysMemory::GetCodePtr(0));
	for (const auto& area : areas)
	{
		const uptr start = (area.code ? code : data) + area.offset;
		if (data && at >= start && at < start + area.size)
			std::snprintf(place, place_size, "%s+%#llx", area.name, static_cast<unsigned long long>(at - start));
	}
	const uptr fastmem = vtlb_private::vtlbdata.fastmem_base;
	if (fastmem && at >= fastmem && at < fastmem + 0x100000000ull)
		std::snprintf(place, place_size, "fastmem, the board's %08llx", static_cast<unsigned long long>(at - fastmem));
	DescribeBoard(board, board_size);
}

// Until the first picture, every 5 seconds: a game that stays black says where it is
static void LogStart()
{
	static u32 runs = 0;
	static bool told = false;
	if (told || s_core_state != CoreState::Running)
		return;
	const bool seen = s_picture_seen;
	if (!seen && runs++ % 300 != 0)
		return;
	told = seen;
	char board[256];
	DescribeBoard(board, sizeof(board));
	Say(RETRO_LOG_INFO, "%s%s", seen ? "the first picture: " : "starting: ", board);
}

// What a frame that took over 25 ms spent the time on, for the first hundred of a game. One that takes several of
// retro_run's waits is logged once, as it ends: a long wait for a file is only counted then.
static void LogLongFrame(std::chrono::steady_clock::duration took, bool finished)
{
	static int logged = 0;
	static double ms = 0.0;
	ms += std::chrono::duration<double, std::milli>(took).count();
	if (!finished)
		return;
	const auto take = [](FrameCosts::Cost& cost, double* cost_ms) {
		*cost_ms = cost.microseconds.exchange(0, std::memory_order_relaxed) / 1000.0;
		return cost.count.exchange(0, std::memory_order_relaxed);
	};
	const double frame_ms = std::exchange(ms, 0.0);
	double code_ms, disc_ms, flash_ms, pipeline_ms;
	const u32 blocks = take(FrameCosts::code, &code_ms), reads = take(FrameCosts::disc, &disc_ms),
			  flash = take(FrameCosts::flash, &flash_ms), pipelines = take(FrameCosts::pipelines, &pipeline_ms);
	if (frame_ms < 25.0 || s_core_state != CoreState::Running || !s_picture_seen || logged >= 100)
		return;
	logged++;
	Say(RETRO_LOG_INFO, "frame %llu took %.0f ms: %u blocks recompiled in %.1f ms, the disc waited for %u times in %.1f ms, "
						"the flash memory's file %u times in %.1f ms, %u GPU pipelines made in %.1f ms",
		static_cast<unsigned long long>(s_frames_done), frame_ms, blocks, code_ms, reads, disc_ms, flash, flash_ms, pipelines, pipeline_ms);
}

static void SetGeometry(int width, int height) // when it has changed
{
	static int shown_width = 640, shown_height = 448;
	if (width == shown_width && height == shown_height)
		return;
	shown_width = width;
	shown_height = height;
	retro_game_geometry geometry = {};
	geometry.base_width = width;
	geometry.base_height = height;
	geometry.max_width = MAX_WIDTH;
	geometry.max_height = MAX_HEIGHT;
	geometry.aspect_ratio = 4.0f / 3.0f;
	environ_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry);
}

// A resolution chosen while the game runs
static void ReadOptions()
{
	bool changed = false;
	if (!s_vulkan || !environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &changed) || !changed)
		return;
	const float resolution = ResolutionOption();
	Host::RunOnCPUThread([resolution]() {
		if (s_settings.GetFloatValue("EmuCore/GS", "upscale_multiplier", 1.0f) == resolution)
			return;
		s_settings.SetFloatValue("EmuCore/GS", "upscale_multiplier", resolution);
		VMManager::ApplySettings();
	}, false);
}

RETRO_API void retro_run(void)
{
	ReadPads();
	LogStart();
	ReadOptions();
	bool stopped, finished;
	const auto start = std::chrono::steady_clock::now();
	{
		std::unique_lock lock(s_mutex);
		if (s_core_state == CoreState::Running)
			s_frames_wanted = s_frames_done + 1;
		s_cv.notify_all();
		// while it starts, and through a frame that takes long, the host keeps running
		s_cv.wait_for(lock, std::chrono::milliseconds(s_core_state == CoreState::Running ? 100 : 16),
			[]() { return s_core_state == CoreState::Stopped || (s_core_state == CoreState::Running && s_frames_done >= s_frames_wanted); });
		stopped = (s_core_state == CoreState::Stopped);
		finished = (s_core_state != CoreState::Running || s_frames_done >= s_frames_wanted);
	}
	LogLongFrame(std::chrono::steady_clock::now() - start, finished);
	SendAudio();
	ShowMessage();
	if (s_vulkan)
	{
		int width, height;
		bool is_new = false;
		if (VulkanHost::ShowPicture(&width, &height, &is_new) && is_new)
		{
			SetGeometry(width, height);
			video_cb(RETRO_HW_FRAME_BUFFER_VALID, width, height, 0);
		}
		else
		{
			video_cb(nullptr, 0, 0, 0); // the last one again
		}
	}
	else
	{
		std::lock_guard lock(s_picture_mutex);
		if (s_picture_new)
			SetGeometry(s_picture_width, s_picture_height);
		if (s_picture.empty())
			s_picture.assign(static_cast<size_t>(s_picture_width) * s_picture_height, 0);
		video_cb(s_picture.data(), s_picture_width, s_picture_height, static_cast<size_t>(s_picture_width) * 4);
		s_picture_new = false;
	}
	if (stopped)
		environ_cb(RETRO_ENVIRONMENT_SHUTDOWN, nullptr);
}

RETRO_API void retro_unload_game(void)
{
	StopBoard();
}

RETRO_API void retro_deinit(void) {}

// SystemStation's own: what the host's loading card shows. 0: nothing, the game has shown a picture; 1: the zipped disc
// is read to index it, *progress from 0 to 1 and about *seconds left; 2: the game starts. (A game that stays black is let be after a minute.)
extern "C" RETRO_API int retro_system246_loading(float* progress, float* seconds)
{
	*progress = *seconds = 0.0f;
	std::scoped_lock lock(s_mutex, s_picture_mutex);
	if (s_core_state == CoreState::Starting && s_indexing && s_index_fraction < 0.9999f)
	{
		*progress = s_index_fraction;
		*seconds = s_index_seconds;
		return 1;
	}
	if (s_core_state == CoreState::Starting)
		return 2;
	return (s_core_state == CoreState::Running && !s_picture_seen && s_frames_done < 3600) ? 2 : 0;
}

// The pad's button a switch is on, or -1: the levers and wheels, Start and the coin aren't for the Buttons page to move
static int PadButton(GenericInputBinding what)
{
	switch (what)
	{
		case GenericInputBinding::Cross: return RETRO_DEVICE_ID_JOYPAD_B;
		case GenericInputBinding::Circle: return RETRO_DEVICE_ID_JOYPAD_A;
		case GenericInputBinding::Square: return RETRO_DEVICE_ID_JOYPAD_Y;
		case GenericInputBinding::Triangle: return RETRO_DEVICE_ID_JOYPAD_X;
		case GenericInputBinding::L1: return RETRO_DEVICE_ID_JOYPAD_L;
		case GenericInputBinding::R1: return RETRO_DEVICE_ID_JOYPAD_R;
		case GenericInputBinding::L2: return RETRO_DEVICE_ID_JOYPAD_L2;
		case GenericInputBinding::R2: return RETRO_DEVICE_ID_JOYPAD_R2;
		default: return -1;
	}
}

// SystemStation's own: the running game's controls, for the host's Buttons page: the names of the one at `index`, and the
// button (RETRO_DEVICE_ID_JOYPAD_*) ApplyControls reads it from; -1 past the last. *number: 0, or which of the buttons
// that do the same it is, from 1.
extern "C" RETRO_API int retro_system246_control(int index, const char** name, int* number)
{
	struct Control
	{
		const char* name;
		int button, number;
	};
	std::vector<Control> controls;
	const auto add = [&controls](std::span<const InputBindingInfo> bindings) {
		for (const InputBindingInfo& bind : bindings)
		{
			const int button = PadButton(bind.generic_mapping);
			const char* const label = bind.display_name;
			if (button >= 0)
				controls.push_back({(label[0] == 'P' && label[1] == '1') ? label + 3 : label, button, 0});
		}
	};
	{
		std::scoped_lock lock(s_mutex);
		if (s_core_state != CoreState::Running && s_core_state != CoreState::Starting)
			return -1;
	}
	switch (ACJV::GetMode())
	{
		case JVS_MODE::LIGHTGUN:
			controls.push_back({"Trigger", RETRO_DEVICE_ID_JOYPAD_R2, 0});
			if (ACJV::GetGunMapping().pedal)
			{
				controls.push_back({"Pedal", RETRO_DEVICE_ID_JOYPAD_L2, 1});
				controls.push_back({"Pedal", RETRO_DEVICE_ID_JOYPAD_B, 2});
				controls.push_back({"Shoot off the screen", RETRO_DEVICE_ID_JOYPAD_Y, 0});
			}
			else
			{
				controls.push_back({"Shoot off the screen", RETRO_DEVICE_ID_JOYPAD_Y, 1});
				controls.push_back({"Shoot off the screen", RETRO_DEVICE_ID_JOYPAD_L2, 2});
			}
			break;
		case JVS_MODE::TOUCH:
			controls = {{"Touch the screen", RETRO_DEVICE_ID_JOYPAD_R2, 1}, {"Touch the screen", RETRO_DEVICE_ID_JOYPAD_B, 2}};
			break;
		case JVS_MODE::DRUM: // DrumControls
			controls = {{"Drum: left face", RETRO_DEVICE_ID_JOYPAD_RIGHT, 1}, {"Drum: left face", RETRO_DEVICE_ID_JOYPAD_DOWN, 2},
				{"Drum: right face", RETRO_DEVICE_ID_JOYPAD_Y, 1}, {"Drum: right face", RETRO_DEVICE_ID_JOYPAD_B, 2},
				{"Drum: left rim", RETRO_DEVICE_ID_JOYPAD_L, 1}, {"Drum: left rim", RETRO_DEVICE_ID_JOYPAD_L2, 2},
				{"Drum: left rim", RETRO_DEVICE_ID_JOYPAD_LEFT, 3}, {"Drum: left rim", RETRO_DEVICE_ID_JOYPAD_UP, 4},
				{"Drum: right rim", RETRO_DEVICE_ID_JOYPAD_R, 1}, {"Drum: right rim", RETRO_DEVICE_ID_JOYPAD_R2, 2},
				{"Drum: right rim", RETRO_DEVICE_ID_JOYPAD_A, 3}, {"Drum: right rim", RETRO_DEVICE_ID_JOYPAD_X, 4}};
			break;
		case JVS_MODE::TWINSTICK:
			add(ACJV::GetTwinstickBindings());
			break;
		case JVS_MODE::DRIVE:
			add(ACJV::GetWheelBindings());
			add(ACJV::GetRacingButtons());
			break;
		case JVS_MODE::FIGHTING:
			add(ACJV::GetFightingButtons());
			break;
		default:
			add(ACJV::GetStandardButtons());
			break;
	}
	if (controls.empty()) // a game with no names of its own: the board's numbered buttons
		add(ACJV::GetButtonBindings());
	if (index < 0 || static_cast<size_t>(index) >= controls.size())
		return -1;
	*name = controls[index].name;
	*number = controls[index].number;
	return controls[index].button;
}

// SystemStation's own: the folders the shelf's games come from, a line each, where MAME's CHDs are looked for. Before a game starts.
extern "C" RETRO_API void retro_system246_folders(const char* list)
{
	s_game_folders.clear();
	for (const std::string_view folder : StringUtil::SplitString(list, '\n', true))
		s_game_folders.emplace_back(folder);
}

RETRO_API void retro_reset(void)
{
	std::lock_guard lock(s_mutex);
	if (s_core_state != CoreState::Running)
		return;
	s_restart = true;
	s_cv.notify_all();
}
RETRO_API unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }

// ---------------------------------------------------------------- save states
static bool LoadStateNow(const std::string& path) // on the CPU thread, between two frames
{
	Common::Timer timer;
	Error error;
	if (SaveState_UnzipFromDisk(path, &error))
	{
		s_state_loaded = true;
		Say(RETRO_LOG_INFO, "state: %s loaded in %.0f ms", path.c_str(), timer.GetTimeMilliseconds());
		return true;
	}
	Say(RETRO_LOG_ERROR, "state: %s not loaded: %s", path.c_str(), error.GetDescription().c_str());
	if (SaveState_LoadStarted())
	{
		// half a state: the board is switched off and on again
		std::lock_guard lock(s_mutex);
		s_restart = true;
	}
	return false;
}

// SystemStation's own, in place of retro_serialize: PCSX2's state is a compressed file, written and read where it is
// kept, and as a buffer it would take the board's memory twice over. Called between frames, and waits for the CPU thread.
extern "C" RETRO_API bool retro_system246_state(const char* path, bool save)
{
	const std::string name(path);
	{
		std::lock_guard lock(s_mutex);
		const bool running = s_core_state == CoreState::Running && s_frames_done > 0;
		if (!save && !running && (s_core_state == CoreState::Starting || s_core_state == CoreState::Running))
		{
			s_state_waiting = name;
			return true;
		}
		if (!running || s_restart)
			return false;
	}
	bool ok = false;
	Host::RunOnCPUThread([&]() {
		if (!save)
		{
			ok = LoadStateNow(name);
			return;
		}
		Common::Timer timer;
		Error error;
		ok = SaveState_WriteToDisk(name.c_str(), &error);
		if (ok)
			Say(RETRO_LOG_INFO, "state: %s saved in %.0f ms", name.c_str(), timer.GetTimeMilliseconds());
		else
			Say(RETRO_LOG_ERROR, "state: %s not saved: %s", name.c_str(), error.GetDescription().c_str());
	}, true);
	return ok;
}

RETRO_API size_t retro_serialize_size(void) { return 0; } // (retro_system246_state)
RETRO_API bool retro_serialize(void*, size_t) { return false; }
RETRO_API bool retro_unserialize(const void*, size_t) { return false; }
RETRO_API void* retro_get_memory_data(unsigned) { return nullptr; }
RETRO_API size_t retro_get_memory_size(unsigned) { return 0; }
RETRO_API void retro_cheat_reset(void) {}
RETRO_API void retro_cheat_set(unsigned, bool, const char*) {}
RETRO_API bool retro_load_game_special(unsigned, const retro_game_info*, size_t) { return false; }
