// SystemStation - PCSX2X6's Vulkan renderer on the libretro host's instance, card and queue. See VulkanHost.cpp.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "common/Pcsx2Defs.h"

#include <libretro.h>
#define VK_NO_PROTOTYPES
#include "vulkan/vulkan.h"
#include <libretro_vulkan.h>

#include <mutex>
#include <string>
#include <vector>

namespace VulkanHost
{
	// What the host gave (create_device), and the device made on it. The device is the host's screen's too, and the
	// host's to destroy: it outlives the game.
	VkInstance GetInstance();
	VkPhysicalDevice GetGPU();
	VkDevice GetDevice();
	PFN_vkGetInstanceProcAddr GetInstanceProcAddr();
	// The extensions the host needs on the device
	const char** GetExtensions(u32* count);

	// Held around every submit and wait: the host's screen uses the same queue, from its own thread
	class QueueLock
	{
	public:
		QueueLock();
		~QueueLock();
		QueueLock(const QueueLock&) = delete;
		QueueLock& operator=(const QueueLock&) = delete;
	};

	// The pictures handed to the host, in turn. On the GS thread:
	static constexpr u32 NUM_PICTURES = 5;
	static constexpr VkFormat PICTURE_FORMAT = VK_FORMAT_R8G8B8A8_UNORM;
	/// One that the host isn't showing, made again if it has another size. False when out of memory.
	bool GetPicture(int width, int height, u32* index, VkImage* image);
	/// Its commands are submitted, and leave it in VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
	void PictureDone(u32 index);
	/// Has a picture that isn't black been drawn? Until then, a small copy of some goes to CheckPicture: RGBA, pitch in
	/// pixels (pcsx2x6_libretro.cpp)
	bool PictureSeen();
	void CheckPicture(const u32* pixels, int width, int height, int pitch);

	// On the host's thread:
	/// GSDeviceVK's: makes the device with what PCSX2X6's renderer uses
	VkDevice CreateDevice(VkQueue* queue, u32* queue_family, std::string* name);
	const retro_hw_render_context_negotiation_interface_vulkan* GetNegotiation();
	void SetInterface(const retro_hw_render_interface_vulkan* host); // at context_reset
	void Destroy(); // at context_destroy, once the GS thread is gone
	/// Gives the host the newest picture. False when there has been none yet.
	bool ShowPicture(int* width, int* height, bool* is_new);
} // namespace VulkanHost
