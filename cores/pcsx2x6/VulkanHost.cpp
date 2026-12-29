// SystemStation - PCSX2X6's Vulkan renderer on the libretro host's instance, card and queue (tools/build-pcsx2x6.sh).
//
// The host (src/core/host.c) has an instance and a card; the core makes the device through libretro's negotiation, with
// the extensions and features PCSX2's renderer wants and the host's swapchain, and the host's screen moves onto it. They
// share its one graphics queue, under the host's lock. PCSX2 draws each finished frame into one of a few images kept
// here (GSDeviceVK::PresentRect, cores/pcsx2x6/patches), and retro_run hands over the newest.
// The images are kept apart from PCSX2's renderer because that one closes and opens again with the board (retro_reset),
// while the host may still be showing the last picture.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "VulkanHost.h"

#include "common/Console.h"

#include <array>
#include <string>

namespace
{
	struct Picture
	{
		VkImage image = VK_NULL_HANDLE;
		VkDeviceMemory memory = VK_NULL_HANDLE;
		VkImageView view = VK_NULL_HANDLE;
		int width = 0, height = 0;
	};

	struct Functions
	{
		PFN_vkGetPhysicalDeviceMemoryProperties GetPhysicalDeviceMemoryProperties;
		PFN_vkDeviceWaitIdle DeviceWaitIdle;
		PFN_vkCreateImage CreateImage;
		PFN_vkDestroyImage DestroyImage;
		PFN_vkGetImageMemoryRequirements GetImageMemoryRequirements;
		PFN_vkAllocateMemory AllocateMemory;
		PFN_vkFreeMemory FreeMemory;
		PFN_vkBindImageMemory BindImageMemory;
		PFN_vkCreateImageView CreateImageView;
		PFN_vkDestroyImageView DestroyImageView;
	};
} // namespace

static constexpr u32 NONE = ~0u;

static VkInstance s_instance = VK_NULL_HANDLE;
static VkPhysicalDevice s_gpu = VK_NULL_HANDLE;
static VkDevice s_device = VK_NULL_HANDLE;
static PFN_vkGetInstanceProcAddr s_get_instance_proc_addr = nullptr;
static std::vector<const char*> s_extensions;
static Functions vk = {};
static const retro_hw_render_interface_vulkan* s_host = nullptr;

static std::mutex s_mutex; // the pictures
static std::array<Picture, VulkanHost::NUM_PICTURES> s_pictures;
static u32 s_newest = NONE; // finished, not shown yet or being shown
static u32 s_shown = NONE; // the host's
static u32 s_drawing = NONE; // the GS thread's

VkInstance VulkanHost::GetInstance() { return s_instance; }
VkPhysicalDevice VulkanHost::GetGPU() { return s_gpu; }
VkDevice VulkanHost::GetDevice() { return s_device; }
PFN_vkGetInstanceProcAddr VulkanHost::GetInstanceProcAddr() { return s_get_instance_proc_addr; }

const char** VulkanHost::GetExtensions(u32* count)
{
	*count = static_cast<u32>(s_extensions.size());
	return s_extensions.data();
}

VulkanHost::QueueLock::QueueLock()
{
	if (s_host)
		s_host->lock_queue(s_host->handle);
}

VulkanHost::QueueLock::~QueueLock()
{
	if (s_host)
		s_host->unlock_queue(s_host->handle);
}

// ---------------------------------------------------------------- the pictures
static void DestroyPicture(Picture& picture) // nothing uses it any more
{
	if (picture.view != VK_NULL_HANDLE)
		vk.DestroyImageView(s_device, picture.view, nullptr);
	if (picture.image != VK_NULL_HANDLE)
		vk.DestroyImage(s_device, picture.image, nullptr);
	if (picture.memory != VK_NULL_HANDLE)
		vk.FreeMemory(s_device, picture.memory, nullptr);
	picture = {};
}

static VkImageViewCreateInfo ViewInfo(VkImage image)
{
	return {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, nullptr, 0, image, VK_IMAGE_VIEW_TYPE_2D, VulkanHost::PICTURE_FORMAT, {},
		{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
}

static bool MakePicture(Picture& picture, int width, int height)
{
	const VkImageCreateInfo info = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, nullptr, 0, VK_IMAGE_TYPE_2D, VulkanHost::PICTURE_FORMAT,
		{static_cast<u32>(width), static_cast<u32>(height), 1}, 1, 1, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_TILING_OPTIMAL,
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
		VK_SHARING_MODE_EXCLUSIVE, 0, nullptr, VK_IMAGE_LAYOUT_UNDEFINED};
	VkResult res = vk.CreateImage(s_device, &info, nullptr, &picture.image);
	if (res == VK_SUCCESS)
	{
		VkMemoryRequirements needs;
		vk.GetImageMemoryRequirements(s_device, picture.image, &needs);
		VkPhysicalDeviceMemoryProperties memory;
		vk.GetPhysicalDeviceMemoryProperties(s_gpu, &memory);
		u32 type = 0;
		while (type < memory.memoryTypeCount && (!((needs.memoryTypeBits >> type) & 1) ||
													!(memory.memoryTypes[type].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)))
			type++;
		const VkMemoryAllocateInfo allocate = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, needs.size, type};
		res = (type == memory.memoryTypeCount) ? VK_ERROR_OUT_OF_DEVICE_MEMORY :
												 vk.AllocateMemory(s_device, &allocate, nullptr, &picture.memory);
	}
	if (res == VK_SUCCESS)
		res = vk.BindImageMemory(s_device, picture.image, picture.memory, 0);
	if (res == VK_SUCCESS)
	{
		const VkImageViewCreateInfo view = ViewInfo(picture.image);
		res = vk.CreateImageView(s_device, &view, nullptr, &picture.view);
	}
	if (res != VK_SUCCESS)
	{
		Console.Error("VK: a %dx%d picture for the host failed: %d", width, height, static_cast<int>(res));
		DestroyPicture(picture);
		return false;
	}
	picture.width = width;
	picture.height = height;
	return true;
}

bool VulkanHost::GetPicture(int width, int height, u32* index, VkImage* image)
{
	{
		std::lock_guard lock(s_mutex);
		// the oldest one that is free, as the frames the host's screen has in flight still read those shown just before
		const u32 last = (s_newest != NONE) ? s_newest : 0;
		s_drawing = NONE;
		for (u32 i = 1; i < NUM_PICTURES && s_drawing == NONE; i++)
		{
			const u32 at = (last + i) % NUM_PICTURES;
			if (at != s_shown)
				s_drawing = at;
		}
	}
	Picture& picture = s_pictures[s_drawing];
	if (picture.width != width || picture.height != height)
	{
		if (picture.image != VK_NULL_HANDLE)
		{
			QueueLock lock;
			vk.DeviceWaitIdle(s_device); // (a change of resolution: rare)
			DestroyPicture(picture);
		}
		if (!MakePicture(picture, width, height))
			return false;
	}
	*index = s_drawing;
	*image = picture.image;
	return true;
}

void VulkanHost::PictureDone(u32 index)
{
	std::lock_guard lock(s_mutex);
	s_newest = index;
	s_drawing = NONE;
}

bool VulkanHost::ShowPicture(int* width, int* height, bool* is_new)
{
	std::lock_guard lock(s_mutex);
	if (s_newest == NONE)
		return false;
	*is_new = (s_shown != s_newest);
	s_shown = s_newest;
	const Picture& picture = s_pictures[s_shown];
	*width = picture.width;
	*height = picture.height;
	if (*is_new && s_host)
	{
		static retro_vulkan_image image; // (the host may keep the pointer until the next one)
		image.image_view = picture.view;
		image.image_layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		image.create_info = ViewInfo(picture.image);
		s_host->set_image(s_host->handle, &image, 0, nullptr, VK_QUEUE_FAMILY_IGNORED);
	}
	return true;
}

// ---------------------------------------------------------------- the device
static bool NegotiateDevice(retro_vulkan_context* context, VkInstance instance, VkPhysicalDevice gpu, VkSurfaceKHR,
	PFN_vkGetInstanceProcAddr get_instance_proc_addr, const char** extensions, unsigned extension_count, const char**,
	unsigned, const VkPhysicalDeviceFeatures*)
{
	s_instance = instance;
	s_gpu = gpu;
	s_device = VK_NULL_HANDLE;
	s_get_instance_proc_addr = get_instance_proc_addr;
	s_extensions.assign(extensions, extensions + extension_count);

	VkQueue queue;
	u32 family;
	std::string name;
	const VkDevice device = VulkanHost::CreateDevice(&queue, &family, &name);
	if (device == VK_NULL_HANDLE)
		return false;
	s_device = device;

	const PFN_vkGetDeviceProcAddr get_device_proc_addr =
		reinterpret_cast<PFN_vkGetDeviceProcAddr>(get_instance_proc_addr(instance, "vkGetDeviceProcAddr"));
	vk.GetPhysicalDeviceMemoryProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceMemoryProperties>(
		get_instance_proc_addr(instance, "vkGetPhysicalDeviceMemoryProperties"));
#define LOAD(name) vk.name = reinterpret_cast<PFN_vk##name>(get_device_proc_addr(device, "vk" #name))
	LOAD(DeviceWaitIdle);
	LOAD(CreateImage);
	LOAD(DestroyImage);
	LOAD(GetImageMemoryRequirements);
	LOAD(AllocateMemory);
	LOAD(FreeMemory);
	LOAD(BindImageMemory);
	LOAD(CreateImageView);
	LOAD(DestroyImageView);
#undef LOAD

	context->gpu = gpu;
	context->device = device;
	context->queue = queue;
	context->queue_family_index = family;
	context->presentation_queue = queue;
	context->presentation_queue_family_index = family;
	return true;
}

const retro_hw_render_context_negotiation_interface_vulkan* VulkanHost::GetNegotiation()
{
	static const retro_hw_render_context_negotiation_interface_vulkan negotiation = {
		RETRO_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE_VULKAN, 1, nullptr, NegotiateDevice, nullptr};
	return &negotiation;
}

void VulkanHost::SetInterface(const retro_hw_render_interface_vulkan* host)
{
	s_host = host;
}

void VulkanHost::Destroy()
{
	if (s_device == VK_NULL_HANDLE)
		return;
	{
		QueueLock lock;
		vk.DeviceWaitIdle(s_device);
	}
	for (Picture& picture : s_pictures)
		DestroyPicture(picture);
	s_newest = s_shown = s_drawing = NONE;
	s_host = nullptr;
	s_device = VK_NULL_HANDLE;
}
