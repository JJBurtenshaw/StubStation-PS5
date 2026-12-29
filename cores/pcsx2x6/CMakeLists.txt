# SystemStation - the libretro core, built inside PCSX2X6's own CMake project (patches/0001-libretro-host.patch adds
# this folder to it when PCSX2X6_LIBRETRO_DIR names it). SPDX-License-Identifier: GPL-3.0-or-later
add_library(pcsx2x6_libretro MODULE pcsx2x6_libretro.cpp pcsx2x6_host.cpp GSDeviceMemory.cpp
	PipelineList.cpp
	VulkanHost.cpp)
set_target_properties(pcsx2x6_libretro PROPERTIES PREFIX "")
target_include_directories(pcsx2x6_libretro PRIVATE
	"${CMAKE_BINARY_DIR}/common/include" "${CMAKE_SOURCE_DIR}/pcsx2" "${CMAKE_SOURCE_DIR}" "${LIBRETRO_INCLUDE}")
target_link_libraries(pcsx2x6_libretro PRIVATE PCSX2_FLAGS PCSX2)
