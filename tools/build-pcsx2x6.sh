#!/usr/bin/env bash
# SystemStation - builds PCSX2X6 (PS2Homebrew-arcade's PCSX2 for the Namco System 246 and 256, GPL-3.0) as a libretro
# core, cores/pcsx2x6. docs/SYSTEM246.md, step 3.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   tools/build-pcsx2x6.sh ps5   -> build/pcsx2x6-ps5/libpcsx2x6.a, for SystemStation (its symbols pcsx2x6_retro_*)
#   tools/build-pcsx2x6.sh pc    -> build/pcsx2x6-pc/pcsx2x6_libretro.so, to try it on Linux
#
# Both make build/pcsx2x6-assets too, what the core reads as it runs: PCSX2X6's game list and fonts, and Proverb, the
# boot loader it starts each game with.
#
#   PCSX2X6_SOURCE  a clone of PCSX2X6 (default ~/pcsx2x6; cloned when missing; it is only read)
#   PCSX2X6_LIBS    ps5: where its libraries' sources are kept (default build/pcsx2x6-libs; downloaded when missing)
#   PCSX2X6_ONLY    ps5: "compile": compile every file and report the ones that fail (porting), no archive
#   PCSX2X6_DEPS    pc: where its libraries are installed (default build/pcsx2x6-deps; built with its own script when
#                   missing)
#
# The PC build, on Ubuntu 24.04: clang-18 lld-18 cmake ninja-build libcurl4-openssl-dev libpcap-dev libdbus-1-dev
# libfontconfig-dev libudev-dev libaio-dev libjpeg-turbo8-dev libxrandr-dev libxi-dev libx11-dev patch perl unzip

set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
target=${1:-ps5}
[[ $target == ps5 || $target == pc ]] || { echo "usage: $0 [ps5|pc]" >&2; exit 2; }
PCSX2X6_COMMIT=9496866a1 # v0.4.2, as cores/pcsx2x6/patches are made for
PROVERB_URL=https://github.com/PS2Homebrew-arcade/proverb/releases/download/nightly/proverb.zip
source=${PCSX2X6_SOURCE:-$HOME/pcsx2x6}
src=$root/build/pcsx2x6-src
assets=$root/build/pcsx2x6-assets
out=$root/build/pcsx2x6-$target
core=$root/cores/pcsx2x6
libretro_include=${LIBRETRO_INCLUDE:-$root/third_party/swanstation/dep/libretro-common/include}
patches=("$core"/patches/*.patch)
mkdir -p "$out"

[[ -d $source/.git ]] || git clone https://github.com/PS2Homebrew-arcade/pcsx2x6 "$source"

# its sources with SystemStation's patches, made again only when they change
stamp="$PCSX2X6_COMMIT $(cat "${patches[@]}" | sha256sum | cut -c1-16)"
if [[ $(cat "$src/.stamp" 2>/dev/null) != "$stamp" ]]; then
    rm -rf "$src"
    mkdir -p "$src"
    git -C "$source" archive --format=tar "$PCSX2X6_COMMIT" | tar -xf - -C "$src"
    for p in "${patches[@]}"; do patch -s -p1 -d "$src" <"$p"; done
    echo "$stamp" >"$src/.stamp"
fi

# what it reads as it runs
mkdir -p "$assets"
cp "$src/bin/resources/GameIndex.yaml" "$assets/"
cp -r "$src/bin/resources/fonts" "$assets/"
mkdir -p "$assets/shaders" # (GLSL, compiled as the game runs)
cp -r "$src/bin/resources/shaders/vulkan" "$src/bin/resources/shaders/common" "$assets/shaders/"
mkdir -p "$assets/pipelines" # (the GPU pipelines a game is known to use, made as it loads: PipelineList.h)
cp "$root"/cores/pcsx2x6/lists/*.bin "$assets/pipelines/"
if [[ ! -d $assets/boot ]]; then
    curl -sSfL -o "$assets/proverb.zip" "$PROVERB_URL"
    rm -rf "$assets/proverb"
    unzip -q "$assets/proverb.zip" 'bin/NM*/boot.elf' -d "$assets/proverb"
    mv "$assets/proverb/bin" "$assets/boot"
    rm -rf "$assets/proverb" "$assets/proverb.zip"
fi

# among the app's assets (the Makefile's APP_ASSETS_OVERLAY; .gitignore keeps them out of git)
if [[ $target == ps5 ]]; then
    rm -rf "$root/systems/system246/assets/pcsx2x6"
    cp -r "$assets" "$root/systems/system246/assets/pcsx2x6"
fi

# ---------------------------------------------------------------- PC
if [[ $target == pc ]]; then
    deps=${PCSX2X6_DEPS:-$root/build/pcsx2x6-deps}
    if [[ ! -f $deps/.done ]]; then
        mkdir -p "$deps"
        # (SDL from its GitHub release, the same file; the script works in the folder it is started from)
        sed 's#https://libsdl.org/release/$SDL.tar.gz#https://github.com/libsdl-org/SDL/releases/download/release-${SDL\#SDL3-}/$SDL.tar.gz#' \
            "$src/.github/workflows/scripts/linux/build-dependencies-runner.sh" \
            >"$src/.github/workflows/scripts/linux/build-dependencies-station.sh"
        (cd "$deps" && bash "$src/.github/workflows/scripts/linux/build-dependencies-station.sh" "$deps")
        touch "$deps/.done"
    fi
    cmake -S "$src" -B "$out/obj" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_COMPILER=clang-18 -DCMAKE_CXX_COMPILER=clang++-18 -DCMAKE_MODULE_LINKER_FLAGS=-fuse-ld=lld-18 \
        -DCMAKE_PREFIX_PATH="$deps" -DCMAKE_BUILD_RPATH="$deps/lib" \
        -DENABLE_QT_UI=OFF -DENABLE_TESTS=OFF -DWAYLAND_API=OFF -DUSE_OPENGL=OFF \
        -DPCSX2X6_LIBRETRO_DIR="$core" -DLIBRETRO_INCLUDE="$libretro_include"
    ninja -C "$out/obj" pcsx2x6_libretro
    cp "$out/obj/bin/pcsx2x6_libretro.so" "$out/"
    ls -l "$out/pcsx2x6_libretro.so"
    exit 0
fi

# ---------------------------------------------------------------- PS5: its libraries
libs=${PCSX2X6_LIBS:-$root/build/pcsx2x6-libs}
mkdir -p "$libs"
fetch() { # file sha256 url folder
    [[ -d $libs/$4 ]] && return 0
    [[ -f $libs/$1 ]] || curl -sSfL -o "$libs/$1" "$3"
    echo "$2  $libs/$1" | sha256sum --check --quiet
    tar -xf "$libs/$1" -C "$libs"
}
# (the versions and checksums are PCSX2X6's own, .github/workflows/scripts/linux/build-dependencies-runner.sh)
fetch freetype-2.14.1.tar.xz 32427e8c471ac095853212a37aef816c60b42052d4d9e48230bab3bdf2936ccc \
    https://sourceforge.net/projects/freetype/files/freetype2/2.14.1/freetype-2.14.1.tar.xz freetype-2.14.1
fetch libpng-1.6.51.tar.xz a050a892d3b4a7bb010c3a95c7301e49656d72a64f1fc709a90b8aded192bed2 \
    https://downloads.sourceforge.net/project/libpng/libpng16/1.6.51/libpng-1.6.51.tar.xz libpng-1.6.51
fetch lz4-1.10.0.tar.gz 537512904744b35e232912055ccf8ec66d768639ff3abe5788d90d792ec5f48b \
    https://github.com/lz4/lz4/releases/download/v1.10.0/lz4-1.10.0.tar.gz lz4-1.10.0
fetch zstd-1.5.7.tar.gz eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3 \
    https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz zstd-1.5.7
fetch plutovg-1.3.2.tar.gz 7bd4e79ce18b1d47517e7e91fbb7cf19d4f01942804a519bc7c0bf32b6325dd5 \
    https://github.com/sammycage/plutovg/archive/v1.3.2/plutovg-1.3.2.tar.gz plutovg-1.3.2
fetch plutosvg-0.0.7.tar.gz 78561b571ac224030cdc450ca2986b4de915c2ba7616004a6d71a379bffd15f3 \
    https://github.com/sammycage/plutosvg/archive/v0.0.7/plutosvg-0.0.7.tar.gz plutosvg-0.0.7
fetch rapidyaml-0.12.1-src.tgz e9efcdd17f86287748793cf21d106e461fcad8d103a3e5a23632afe93828660d \
    https://github.com/biojppm/rapidyaml/releases/download/v0.12.1/rapidyaml-0.12.1-src.tgz rapidyaml-0.12.1-src
# GLSL to SPIR-V, behind shaderc's interface (compat/pcsx2x6_shaderc.cpp): glslang at the commit PS5SX2 uses
fetch glslang-275822a.tar.gz 6be228a9ee9d5646a74cbf86e2202f4d77f0259ca7c6db9be438ae5fada63120 \
    https://codeload.github.com/KhronosGroup/glslang/tar.gz/275822a glslang-275822a
fetch shaderc-2026.2.tar.gz f924178e75e3293082481b25ed64d5e48a795b479dac3bd3c83d23070855df42 \
    https://codeload.github.com/google/shaderc/tar.gz/refs/tags/v2026.2 shaderc-2026.2
glslang=$libs/glslang-275822a shaderc=$libs/shaderc-2026.2
ft=$libs/freetype-2.14.1 png=$libs/libpng-1.6.51 lz4=$libs/lz4-1.10.0/lib zstd=$libs/zstd-1.5.7/lib
vg=$libs/plutovg-1.3.2 svg=$libs/plutosvg-0.0.7 ryml=$libs/rapidyaml-0.12.1-src
mkdir -p "$out/include/libzip"
# the files their CMake projects write
cp "$png/scripts/pnglibconf.h.prebuilt" "$out/include/pnglibconf.h"
sed -e 's/\${libzip_VERSION}/1.10.1/; s/\${libzip_VERSION_MAJOR}/1/; s/\${libzip_VERSION_MINOR}/10/; s/\${libzip_VERSION_PATCH}/1/' \
    -e 's/^#cmakedefine ZIP_STATIC.*/#define ZIP_STATIC/; s/^\${LIBZIP_TYPES_INCLUDE}/#include <inttypes.h>/; /^\${ZIP_NULLABLE_DEFINES}/d' \
    -e 's/^typedef \${ZIP_\(U\{0,1\}\)INT\([0-9]*\)_T} /typedef \1int\2_t /; s/^typedef Uint/typedef uint/' \
    "$src/3rdparty/libzip/cmake-zipconf.h.in" >"$out/include/libzip/zipconf.h"
cat >"$out/include/libzip/config.h" <<EOF
#pragma once
#include "zipconf.h"
#define HAVE_FCHMOD
#define HAVE_FILENO
#define HAVE_FSEEKO
#define HAVE_FTELLO
#define HAVE_LOCALTIME_R
#define HAVE_SNPRINTF
#define HAVE_STDBOOL_H
#define HAVE_STRCASECMP
#define HAVE_STRDUP
#define HAVE_STRINGS_H
#define HAVE_STRTOLL
#define HAVE_STRTOULL
#define HAVE_UNISTD_H
#define HAVE_LIBZSTD
#define SIZEOF_OFF_T 8
#define SIZEOF_SIZE_T 8
#define PACKAGE "Pcsx2"
#define VERSION "1.10.1"
EOF
(cd "$out/include/libzip" && cmake "-DPROJECT_SOURCE_DIR=$src/3rdparty/libzip" \
    -P "$src/3rdparty/libzip/cmake/GenerateZipErrorStrings.cmake")
mkdir -p "$out/include/glslang"
python3 -I "$glslang/build_info.py" "$glslang" -i "$glslang/build_info.h.tmpl" -o "$out/include/glslang/build_info.h"
cat >"$out/include/svnrev.h" <<EOF
#define GIT_TAG "v0.4.2"
#define GIT_TAGGED_COMMIT 1
#define GIT_TAG_HI 0
#define GIT_TAG_MID 4
#define GIT_TAG_LO 2
#define GIT_REV "v0.4.2"
#define GIT_HASH "$PCSX2X6_COMMIT"
#define GIT_DATE ""
EOF

# ---------------------------------------------------------------- PS5: the files
x=$src/3rdparty
mapfile -t sources < <(
    # PCSX2X6, as its CMake builds it for Linux without its desktop interface; what needs a desktop's libraries, and
    # what is the system's own, is in cores/pcsx2x6/compat.
    find "$src/common" "$src/common/emitter" -maxdepth 1 -name '*.cpp' |
        grep -vE '/(PrecompiledHeader|HTTPDownloaderCurl|WindowInfo)\.cpp$' |
        grep -vE '/(HTTPDownloaderWinHTTP|RedtapeWilCom|StackWalker)\.cpp$' | sort
    echo "$src/common/Linux/LnxThreads.cpp"
    # (PCSX2X6's list has every file but the platforms' own)
    find "$src/pcsx2" -name '*.cpp' |
        grep -vE '/(arm64|CDVD/(Darwin|Linux|Windows)|DEV9/Win32|DX11|DX12|OpenGL|RDebug|Windows|windows)/' |
        grep -vE '/(IopModuleNames|PrecompiledHeader|pcap_io|usb-pad-sdl-ff|audiodev-cubeb)\.cpp$|\.arm64\.cpp$' |
        grep -vE '/(Cubeb|SDL)AudioStream\.cpp$|/(DInput|Evdev|RawInput|SDLInput|Win32RawInput|XInput)(Input)?Source\.cpp$' |
        grep -vE '/cam-(jpeg|linux|windows)\.cpp$' | sort
    printf '%s\n' "$core"/*.cpp "$core"/compat/*.cpp
    # its bundled libraries
    find "$x/ccc/src/ccc" "$x/freesurround/src" "$x/soundtouch/source/SoundTouch" -name '*.cpp' | sort
    find "$x/imgui/src" -name '*.cpp' | sort
    find "$x/fmt/src" -name 'format.cc' -o -path "$x/fmt/src/os.cc" | sort
    find "$x/demangler/src" -maxdepth 1 -name '*.c' | grep -v /argv.c | sort
    find "$x/zydis/src" "$x/zydis/dependencies/zycore/src" -name '*.c' | sort
    find "$x/libchdr/src" "$x/simpleini/src" -name '*.c' | sort
    sed -n 's#^[[:space:]]*\(src/[A-Za-z0-9]*\.c\).*#\1#p' "$x/lzma/CMakeLists.txt" | sort -u | sed "s#^#$x/lzma/#"
    sed -n 's#^[[:space:]]*\(src/[A-Za-z0-9_/]*\.c\).*#\1#p' "$x/rcheevos/CMakeLists.txt" | sort -u |
        sed "s#^#$x/rcheevos/#"
    sed -n 's#^[[:space:]]*\(lib/\)\{0,1\}\(zip_[a-z0-9_-]*\.c\).*#\2#p' "$x/libzip/CMakeLists.txt" | sort -u |
        grep -v win32 | sed "s#^#$x/libzip/lib/#"
    echo "$x/libzip/lib/zip_algorithm_zstd.c"
    echo "$out/include/libzip/zip_err_str.c"
    # the others
    find "$glslang/glslang/MachineIndependent" "$glslang/glslang/GenericCodeGen" "$glslang/glslang/CInterface" \
        "$glslang/glslang/ResourceLimits" "$glslang/glslang/OSDependent/Unix" "$glslang/SPIRV" -name '*.cpp' | sort
    find "$png" -maxdepth 1 -name 'png*.c' | grep -v pngtest | sort
    printf '%s\n' "$lz4/lz4.c" "$lz4/lz4hc.c"
    find "$zstd/common" "$zstd/compress" "$zstd/decompress" -name '*.c' | sort
    find "$vg/source" -name '*.c' | sort
    echo "$svg/source/plutosvg.c"
    find "$ryml/src" "$ryml/ext/c4core/src" -name '*.cpp' -not -path '*/fast_float/*' | sort
    for f in autofit/autofit.c base/ftbase.c base/ftbbox.c base/ftbitmap.c base/ftdebug.c base/ftglyph.c \
        base/ftinit.c base/ftmm.c base/ftstroke.c base/ftsynth.c base/ftsystem.c cff/cff.c gzip/ftgzip.c \
        psaux/psaux.c pshinter/pshinter.c psnames/psnames.c raster/raster.c sfnt/sfnt.c smooth/smooth.c svg/svg.c \
        truetype/truetype.c; do
        echo "$ft/src/$f"
    done
)
printf '%s\n' "${sources[@]}" >"$out/sources.txt"
for s in "${sources[@]}"; do
    [[ -f $s ]] || { echo "missing source $s" >&2; exit 1; }
done
[[ ${PCSX2X6_ONLY:-} == list ]] && exit 0

# ---------------------------------------------------------------- PS5: compiling
sdk="${PS5_PAYLOAD_SDK:-$root/.deps/native/ps5-payload-sdk}"
[[ -d $sdk ]] || bash "$root/tools/setup-native-dependencies.sh" >/dev/null
export PS5_PAYLOAD_SDK=$sdk USE_CCACHE=${USE_CCACHE:-0}
jobs=${BUILD_JOBS:-$(nproc 2>/dev/null || echo 4)}
cc=(sh "$root/tooling/prospero-clang18")
# PCSX2's flags (cmake/BuildParameters.cmake) for the PS5's processor, Zen 2, and its 16 KiB pages
common=(-DNDEBUG -fPIC -march=znver2 -mtune=znver2 -fvisibility=hidden -ffunction-sections -fdata-sections
    -DPNG_INTEL_SSE_OPT=0 -DZSTD_DISABLE_ASM -DZSTD_TRACE=0)
# (after the others' folders: lz4's has an older xxhash.h than PCSX2's)
common_last=(-I"$out/include" -I"$png" -I"$lz4" -I"$zstd" -I"$root/.deps/native/zlib/root/usr/include")
emulator=(-O3 -ffp-contract=fast -fno-strict-aliasing -Wall -Wno-unused-function -Wno-missing-braces -Wno-parentheses
    -Wno-unknown-pragmas -DPCSX2X6_LIBRETRO -D_M_X86=1 -D__POSIX__ -DOVERRIDE_HOST_PAGE_SIZE=0x4000
    -DOVERRIDE_HOST_CACHE_LINE_SIZE=64 -DXBYAK_NO_EXCEPTION -DFMT_USE_EXCEPTIONS=0 -DFMT_USE_RTTI=0
    -DSOUNDTOUCH_FLOAT_SAMPLES -DST_NO_EXCEPTION_HANDLING -DZYCORE_STATIC_BUILD -DZYDIS_STATIC_BUILD
    -DPLUTOSVG_HAS_FREETYPE -DPLUTOVG_BUILD_STATIC -DPLUTOSVG_BUILD_STATIC
    -DENABLE_VULKAN -DPCSX2X6_STATIC_SHADERC -I"$shaderc/libshaderc/include"
    -DIMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS -DHAVE_DECL_BASENAME=1 -DHAVE_LIMITS_H=1 -DHAVE_STDLIB_H=1 -DHAVE_STRING_H=1
    -I"$core/compat/include" -I"$core" -I"$libretro_include" -I"$src" -I"$src/pcsx2" -I"$x/xbyak" -I"$x/include"
    -I"$x/ffmpeg/include" -I"$x/zydis/include" -I"$x/zydis/dependencies/zycore/include" -I"$x/fast_float/include"
    -I"$x/imgui/include" -I"$x/libchdr/include" -I"$x/rcheevos/include" -I"$x/discord-rpc/include"
    -I"$x/rapidjson/include" -I"$x/simpleini/include" -I"$x/freesurround/include" -I"$x/soundtouch/soundtouch"
    -I"$x/lzma/include" -I"$x/demangler/include" -I"$x/ccc/src" -I"$x/fmt/include" -I"$x/libzip/lib"
    -I"$out/include/libzip" -I"$x/cpuinfo/include" -I"$x/cubeb/include" -I"$x/vulkan/include"
    -I"$ryml/src" -I"$ryml/ext/c4core/src" -I"$ft/include" -I"$vg/include" -I"$svg/source")

stamp="$stamp $( (printf '%s ' "${common[@]}" "${common_last[@]}" "${emulator[@]}"; cat "$core"/*.h "$core"/compat/include/*.h "$core"/compat/include/*/*) | sha256sum | cut -c1-16)"
if [[ $(cat "$out/obj/.stamp" 2>/dev/null) != "$stamp" ]]; then
    rm -rf "$out/obj"
    mkdir -p "$out/obj"
    echo "$stamp" >"$out/obj/.stamp"
fi

compile() { # src obj
    local flags=("${common[@]}") lang=(-std=gnu11)
    [[ $1 == *.c ]] || lang=(-x c++ -std=gnu++20 -fno-exceptions)
    case $1 in
    "$core"/compat/pcsx2x6_shaderc.cpp) flags+=("${emulator[@]}" -I"$glslang") ;;
    "$glslang"/*) flags+=(-O2 -w -DENABLE_SPIRV=1 -DENABLE_OPT=0 -I"$glslang" -I"$out/include") ;;
    "$src"/common/* | "$src"/pcsx2/* | "$core"/*) flags+=("${emulator[@]}") ;;
    "$x"/soundtouch/*) flags+=(-O3 -ffast-math -w "${emulator[@]:3}") ;;
    "$x"/lzma/src/AesOpt.c) flags+=(-O2 -w -mvaes -D_7ZIP_ST -I"$x/lzma/include") ;; # (used if the CPU has it)
    "$x"/lzma/*) flags+=(-O2 -w -D_7ZIP_ST -I"$x/lzma/include") ;;
    "$x"/rcheevos/*) flags+=(-O2 -w -DRC_NO_THREADS=1 -DRC_HASH_NO_DISC -DRC_HASH_NO_ENCRYPTED -DRC_HASH_NO_ROM
        -DRC_HASH_NO_ZIP -I"$x/rcheevos/include") ;;
    "$x"/zydis/*) flags+=(-w "${emulator[@]}" -I"$x/zydis/src" -I"$x/zydis/dependencies/zycore/src") ;;
    "$ft"/*) flags+=(-O2 -w -DFT2_BUILD_LIBRARY -DFT_CONFIG_OPTION_SYSTEM_ZLIB -DFT_CONFIG_MODULES_H="<ftmodule-ps5.h>"
        -I"$core/compat/include" -I"$ft/include") ;;
    "$vg"/*) flags+=(-O2 -w -DPLUTOVG_BUILD -DPLUTOVG_BUILD_STATIC -I"$vg/include") ;;
    "$png"/* | "$lz4"/* | "$zstd"/*) flags+=(-O2 -w) ;;
    *) flags+=(-w "${emulator[@]}") ;;
    esac
    "${cc[@]}" "${lang[@]}" "${flags[@]}" "${common_last[@]}" -c "$1" -o "$2" 2>"$2.log" || { rm -f "$2"; return 1; }
}
echo "==> [pcsx2x6] building $PCSX2X6_COMMIT (${#sources[@]} files, $jobs jobs)"
objects=() pids=() srcs=() failed=()
reap() {
    wait "${pids[0]}" || failed+=("${srcs[0]}")
    pids=("${pids[@]:1}") srcs=("${srcs[@]:1}")
}
object() { # the object of a source file
    local rel=${1#"$src/"}
    rel=${rel#"$libs/"} rel=${rel#"$out/"} rel=${rel#"$root/"}
    echo "$out/obj/${rel//\//_}.o"
}
for s in "${sources[@]}"; do
    obj=$(object "$s")
    objects+=("$obj")
    [[ -f $obj && ! $s -nt $obj ]] && continue
    compile "$s" "$obj" &
    pids+=($!) srcs+=("$s")
    ((${#pids[@]} < jobs)) || reap
done
while ((${#pids[@]})); do reap; done
if ((${#failed[@]})); then
    echo "==> [pcsx2x6] ${#failed[@]} files failed:" >&2
    for s in "${failed[@]}"; do
        echo "--- ${s#"$src/"}" >&2
        grep -m3 'error' "$(object "$s").log" >&2 || head -3 "$(object "$s").log" >&2
    done
    exit 1
fi
[[ ${PCSX2X6_ONLY:-} == compile ]] && { echo "==> [pcsx2x6] every file compiles"; exit 0; }

# ---------------------------------------------------------------- PS5: the archive
echo "==> [pcsx2x6] isolating its symbols"
llvm=$(dirname "$(command -v llvm-ar-18 || command -v llvm-ar)")
ar="$llvm/llvm-ar-18"; [[ -x $ar ]] || ar="$llvm/llvm-ar"
objcopy="$llvm/llvm-objcopy-18"; [[ -x $objcopy ]] || objcopy="$llvm/llvm-objcopy"
nm="$llvm/llvm-nm-18"; [[ -x $nm ]] || nm="$llvm/llvm-nm"
lld=$(command -v ld.lld-18 || command -v ld.lld)
work="$out/isolate"
rm -rf "$work"
mkdir -p "$work"
"$lld" -r --wrap=pthread_create -o "$work/pcsx2x6.o" "${objects[@]}"
"$nm" --defined-only --extern-only "$work/pcsx2x6.o" | awk '{print $NF}' | grep -E '^retro_' | sort -u >"$work/api.txt"
grep -q '^retro_run$' "$work/api.txt" || { echo "no retro_* symbols in PCSX2X6's core" >&2; exit 1; }
sed 's/.*/& pcsx2x6_&/' "$work/api.txt" >"$work/rename.txt"
"$objcopy" --keep-global-symbols="$work/api.txt" "$work/pcsx2x6.o" "$work/pcsx2x6-local.o"
"$objcopy" --redefine-syms="$work/rename.txt" "$work/pcsx2x6-local.o" "$work/pcsx2x6-ps5.o"
rm -f "$out/libpcsx2x6.a"
"$ar" rcs "$out/libpcsx2x6.a" "$work/pcsx2x6-ps5.o"
ls -l "$out/libpcsx2x6.a"
