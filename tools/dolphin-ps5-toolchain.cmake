# TriforceStation - CMake's toolchain for Dolphin on the PS5 (tools/build-dolphin.sh passes it): the console's system is
# FreeBSD's, its CPU Zen 2; the compiler is the app's own wrapper, build/dolphin-ps5/bin/cc and c++ (DOLPHIN_PS5_BIN).
# SPDX-License-Identifier: GPL-3.0-or-later
set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_VERSION 11)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES DOLPHIN_PS5_BIN DOLPHIN_PS5_LLVM)
set(CMAKE_C_COMPILER "${DOLPHIN_PS5_BIN}/cc")
set(CMAKE_CXX_COMPILER "${DOLPHIN_PS5_BIN}/c++")
set(CMAKE_ASM_COMPILER "${DOLPHIN_PS5_BIN}/cc")
set(CMAKE_AR "${DOLPHIN_PS5_LLVM}/llvm-ar" CACHE FILEPATH "")
set(CMAKE_RANLIB "${DOLPHIN_PS5_LLVM}/llvm-ranlib" CACHE FILEPATH "")
# the PS5's programs aren't linked by CMake: a check compiles, no more
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
# nothing of the computer's own libraries and headers
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
