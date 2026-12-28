# TriforceStation's libretro core for Dolphin, built inside Dolphin's own CMake build (tools/build-dolphin.sh passes
# -DSTATION_CORE_DIR=<this folder>; cores/dolphin/dolphin-ps5.patch makes Dolphin's CMakeLists.txt add it).
#   STATION_LIBRETRO_INCLUDE  where libretro.h and libretro_vulkan.h are
#   STATION_DATA_ROOT, STATION_SYS_DIR  the console's folders, for a build that runs elsewhere (a PC)
add_library(dolphin-station STATIC dolphin_libretro.cpp)
target_include_directories(dolphin-station PRIVATE "${STATION_LIBRETRO_INCLUDE}")
target_link_libraries(dolphin-station PRIVATE core uicommon videovulkan)
# (Dolphin's Vulkan loader header, which the core shares: its own Vulkan headers and memory allocator)
target_include_directories(dolphin-station PRIVATE
  "${PROJECT_SOURCE_DIR}/Externals/Vulkan-Headers/include"
  "${PROJECT_SOURCE_DIR}/Externals/VulkanMemoryAllocator/include")
if(STATION_DATA_ROOT)
  target_compile_definitions(dolphin-station PRIVATE DOLPHIN_DATA_ROOT="${STATION_DATA_ROOT}")
endif()
if(STATION_SYS_DIR)
  target_compile_definitions(dolphin-station PRIVATE DOLPHIN_SYS_DIR="${STATION_SYS_DIR}")
endif()
