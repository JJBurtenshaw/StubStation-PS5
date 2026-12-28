// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team, SystemStation
// SPDX-License-Identifier: GPL-3.0+
//
// PCSX2X6 on the PS5: the parts of PCSX2 that need a desktop's libraries (cubeb, SDL, libpcap, curl, a window system,
// Discord, a disc drive), each answering that it has nothing. The libretro core uses none of them.

#include "CDVD/CDVDdiscReader.h"
#include "DEV9/pcap_io.h"
#include "Host/AudioStream.h"
#include "Input/SDLInputSource.h"
#include "USB/usb-mic/audiodev-cubeb.h"
#include "USB/usb-pad/usb-pad-sdl-ff.h"

#include "common/Error.h"
#include "common/HTTPDownloader.h"
#include "common/WindowInfo.h"

#include "discord_rpc.h"

// ------------------------------------------------------------------------------------------------ common

std::unique_ptr<HTTPDownloader> HTTPDownloader::Create(std::string user_agent)
{
	return nullptr;
}

std::optional<float> WindowInfo::QueryRefreshRateForWindow(const WindowInfo& wi)
{
	return std::nullopt;
}

extern "C" {

void Discord_Initialize(const char*, DiscordEventHandlers*, int, const char*)
{
}

void Discord_Shutdown(void)
{
}

void Discord_RunCallbacks(void)
{
}

void Discord_UpdatePresence(const DiscordRichPresence*)
{
}

void Discord_ClearPresence(void)
{
}

} // extern "C"

// ------------------------------------------------------------------------------------------------ the C library's
//
// Two functions the console's doesn't have, and two that an app isn't given (they are the system's processes')

#include <cerrno>
#include <ctime>
#include <unistd.h>

extern "C" ssize_t readlink(const char*, char*, size_t)
{
	errno = EINVAL; // not a link
	return -1;
}

extern "C" int symlink(const char*, const char*)
{
	errno = EPERM;
	return -1;
}

extern "C" int lockf(int, int, off_t)
{
	return 0; // (nothing else has the memory cards' files open)
}

extern "C" time_t timegm(struct tm* tm)
{
	// days since 1970 from a date of the Gregorian calendar, years starting in March
	const s64 months = static_cast<s64>(tm->tm_year) * 12 + tm->tm_mon + 1900 * 12 - 2;
	const s64 year = (months >= 0 ? months : months - 11) / 12, month = months - year * 12;
	const s64 days = year * 365 + (year / 4 - year / 100 + year / 400) + (month * 153 + 2) / 5 + tm->tm_mday - 1 - 719468;
	return static_cast<time_t>(days * 86400 + tm->tm_hour * 3600 + tm->tm_min * 60 + tm->tm_sec);
}

// ------------------------------------------------------------------------------------------------ sound

std::vector<std::pair<std::string, std::string>> AudioStream::GetCubebDriverNames()
{
	return {};
}

std::vector<AudioStream::DeviceInfo> AudioStream::GetCubebOutputDevices(const char* driver)
{
	return {};
}

std::unique_ptr<AudioStream> AudioStream::CreateCubebAudioStream(u32 sample_rate, const AudioStreamParameters& parameters,
	const char* driver_name, const char* device_name, AudioSynchronizationMode sync_mode, Error* error)
{
	Error::SetStringView(error, "No cubeb on the PS5.");
	return nullptr;
}

std::unique_ptr<AudioStream> AudioStream::CreateSDLAudioStream(u32 sample_rate, const AudioStreamParameters& parameters,
	AudioSynchronizationMode sync_mode, Error* error)
{
	Error::SetStringView(error, "No SDL on the PS5.");
	return nullptr;
}

namespace usb_mic::audiodev_cubeb
{
	CubebAudioDevice::CubebAudioDevice(AudioDir dir, u32 channels, std::string devname, s32 latency)
		: AudioDevice(dir, channels)
	{
	}

	CubebAudioDevice::~CubebAudioDevice() = default;

	std::vector<std::pair<std::string, std::string>> CubebAudioDevice::GetDeviceList(bool input)
	{
		return {};
	}

	uint32_t CubebAudioDevice::GetBuffer(short* buff, uint32_t frames)
	{
		std::memset(buff, 0, frames * mChannels * sizeof(short));
		return frames;
	}

	uint32_t CubebAudioDevice::SetBuffer(short* buff, uint32_t frames)
	{
		return frames;
	}

	bool CubebAudioDevice::GetFrames(uint32_t* size)
	{
		return true;
	}

	void CubebAudioDevice::SetResampling(int samplerate)
	{
	}

	bool CubebAudioDevice::Start()
	{
		return true;
	}

	void CubebAudioDevice::Stop()
	{
	}
} // namespace usb_mic::audiodev_cubeb

// ------------------------------------------------------------------------------------------------ input

void SDLInputSource::ResetRGBForAllPlayers(SettingsInterface& si)
{
}

namespace usb_pad
{
	std::unique_ptr<SDLFFDevice> SDLFFDevice::Create(const std::string_view device)
	{
		return nullptr;
	}

	SDLFFDevice::~SDLFFDevice() = default;

	void SDLFFDevice::SetConstantForce(int level)
	{
	}

	void SDLFFDevice::SetSpringForce(const parsed_ff_data& ff)
	{
	}

	void SDLFFDevice::SetDamperForce(const parsed_ff_data& ff)
	{
	}

	void SDLFFDevice::SetFrictionForce(const parsed_ff_data& ff)
	{
	}

	void SDLFFDevice::SetAutoCenter(int value)
	{
	}

	void SDLFFDevice::DisableForce(EffectID force)
	{
	}
} // namespace usb_pad

// ------------------------------------------------------------------------------------------------ network

PCAPAdapter::PCAPAdapter() = default;

PCAPAdapter::~PCAPAdapter() = default;

bool PCAPAdapter::blocks()
{
	return false;
}

bool PCAPAdapter::isInitialised()
{
	return false;
}

bool PCAPAdapter::recv(NetPacket* pkt)
{
	return false;
}

bool PCAPAdapter::send(NetPacket* pkt)
{
	return false;
}

void PCAPAdapter::reloadSettings()
{
}

std::vector<AdapterEntry> PCAPAdapter::GetAdapters()
{
	return {};
}

AdapterOptions PCAPAdapter::GetAdapterOptions()
{
	return AdapterOptions::None;
}

// ------------------------------------------------------------------------------------------------ disc drive

std::vector<std::string> GetOpticalDriveList()
{
	return {};
}

void GetValidDrive(std::string& drive)
{
	drive.clear();
}

IOCtlSrc::IOCtlSrc(std::string filename)
	: m_filename(std::move(filename))
{
}

IOCtlSrc::~IOCtlSrc() = default;

bool IOCtlSrc::Reopen(Error* error)
{
	Error::SetStringView(error, "No disc drive.");
	return false;
}

void IOCtlSrc::SetSpindleSpeed(bool restore_defaults) const
{
}

u32 IOCtlSrc::GetSectorCount() const
{
	return 0;
}

u32 IOCtlSrc::GetLayerBreakAddress() const
{
	return 0;
}

s32 IOCtlSrc::GetMediaType() const
{
	return 0;
}

const std::vector<toc_entry>& IOCtlSrc::ReadTOC() const
{
	return m_toc;
}

bool IOCtlSrc::ReadSectors2048(u32 sector, u32 count, u8* buffer) const
{
	return false;
}

bool IOCtlSrc::ReadSectors2352(u32 sector, u32 count, u8* buffer) const
{
	return false;
}

bool IOCtlSrc::ReadTrackSubQ(cdvdSubQ* subq) const
{
	return false;
}

bool IOCtlSrc::DiscReady()
{
	return false;
}
