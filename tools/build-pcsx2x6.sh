#!/usr/bin/env bash
# SystemStation - builds PCSX2X6 (PS2Homebrew-arcade's PCSX2 for the Namco System 246 and 256, GPL-3.0) as a libretro
# core, cores/pcsx2x6. docs/SYSTEM246.md, step 3. For now a PC (Linux) build only: the PS5's archive comes next.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   tools/build-pcsx2x6.sh   -> build/pcsx2x6-pc/pcsx2x6_libretro.so, and build/pcsx2x6-pc/assets for it
#
#   PCSX2X6_SOURCE  a clone of PCSX2X6 (default ~/pcsx2x6; cloned when missing; it is only read)
#   PCSX2X6_DEPS    where its libraries are installed (default build/pcsx2x6-deps; built with its own script when missing)
#
# Ubuntu 24.04: clang-18 lld-18 cmake ninja-build libcurl4-openssl-dev libpcap-dev libdbus-1-dev libfontconfig-dev
# libudev-dev libaio-dev libjpeg-turbo8-dev libxrandr-dev libxi-dev libx11-dev patch perl unzip

set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
PCSX2X6_COMMIT=9496866a1 # v0.4.2, as cores/pcsx2x6/patches are made for
PROVERB_URL=https://github.com/PS2Homebrew-arcade/proverb/releases/download/nightly/proverb.zip
source=${PCSX2X6_SOURCE:-$HOME/pcsx2x6}
out=$root/build/pcsx2x6-pc
deps=${PCSX2X6_DEPS:-$root/build/pcsx2x6-deps}
patches=("$root"/cores/pcsx2x6/patches/*.patch)

[[ -d $source/.git ]] || git clone https://github.com/PS2Homebrew-arcade/pcsx2x6 "$source"

# its sources with SystemStation's patches, made again only when they change
stamp="$PCSX2X6_COMMIT $(cat "${patches[@]}" | sha256sum | cut -c1-16)"
if [[ $(cat "$out/src/.stamp" 2>/dev/null) != "$stamp" ]]; then
    rm -rf "$out/src"
    mkdir -p "$out/src"
    git -C "$source" archive --format=tar "$PCSX2X6_COMMIT" | tar -xf - -C "$out/src"
    for p in "${patches[@]}"; do patch -s -p1 -d "$out/src" <"$p"; done
    echo "$stamp" >"$out/src/.stamp"
fi

if [[ ! -f $deps/.done ]]; then
    mkdir -p "$deps"
    # (SDL from its GitHub release, the same file; the script works in the folder it is started from)
    sed 's#https://libsdl.org/release/$SDL.tar.gz#https://github.com/libsdl-org/SDL/releases/download/release-${SDL\#SDL3-}/$SDL.tar.gz#' \
        "$out/src/.github/workflows/scripts/linux/build-dependencies-runner.sh" \
        >"$out/src/.github/workflows/scripts/linux/build-dependencies-station.sh"
    (cd "$deps" && bash "$out/src/.github/workflows/scripts/linux/build-dependencies-station.sh" "$deps")
    touch "$deps/.done"
fi

cmake -S "$out/src" -B "$out/obj" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=clang-18 -DCMAKE_CXX_COMPILER=clang++-18 -DCMAKE_MODULE_LINKER_FLAGS=-fuse-ld=lld-18 \
    -DCMAKE_PREFIX_PATH="$deps" -DCMAKE_BUILD_RPATH="$deps/lib" \
    -DENABLE_QT_UI=OFF -DENABLE_TESTS=OFF -DWAYLAND_API=OFF -DUSE_OPENGL=OFF \
    -DPCSX2X6_LIBRETRO_DIR="$root/cores/pcsx2x6" \
    -DLIBRETRO_INCLUDE="${LIBRETRO_INCLUDE:-$root/third_party/swanstation/dep/libretro-common/include}"
ninja -C "$out/obj" pcsx2x6_libretro
cp "$out/obj/bin/pcsx2x6_libretro.so" "$out/"

# what it reads as it runs: PCSX2X6's game list and fonts, and the boot loader (Proverb) built for each game
mkdir -p "$out/assets"
cp "$out/src/bin/resources/GameIndex.yaml" "$out/assets/"
cp -r "$out/src/bin/resources/fonts" "$out/assets/"
if [[ ! -d $out/assets/boot ]]; then
    curl -sSfL -o "$out/proverb.zip" "$PROVERB_URL"
    rm -rf "$out/proverb"
    unzip -q "$out/proverb.zip" 'bin/NM*/boot.elf' -d "$out/proverb"
    mv "$out/proverb/bin" "$out/assets/boot"
fi
ls -l "$out/pcsx2x6_libretro.so"
