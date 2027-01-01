#!/usr/bin/env bash
# TriforceStation - builds Dolphin's core (the GameCube, Wii and Triforce emulator, GPL-2.0-or-later) and
# TriforceStation's libretro core for it (cores/dolphin/dolphin_libretro.cpp) for the PS5 as one static archive, packed
# the way tools/build-flycast.sh packs Flycast.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   tools/build-dolphin.sh   -> build/dolphin-ps5/libdolphin.a, systems/triforce/assets/dolphin-sys
#
# Sources:
#   DOLPHIN_SOURCE  a checkout of Dolphin (default ~/dolphin; cloned at DOLPHIN_COMMIT when missing), its submodules
#                   fetched as needed; it is copied to build/dolphin-src, and cores/dolphin/dolphin-ps5.patch applied to
#                   the copy (cores/dolphin/export-patch.sh writes the patch)
#   LIBCHDR_SOURCE  a checkout of libchdr (default: libchdr beside DOLPHIN_SOURCE; fetched at LIBCHDR_COMMIT)
#
# Built by Dolphin's own CMake: its core, UICommon and the Vulkan renderer; no Qt, OpenGL, SDL, USB, network services,
# achievements or audio backends (the app has its own). Dolphin's objects and libraries are linked into one relocatable
# object, every symbol but the libretro core's made local, and those renamed dolphin_retro_*: its copies of zlib, zstd,
# glslang, ImGui... stay out of the app's way.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
DOLPHIN_COMMIT=${DOLPHIN_COMMIT:-2612} # dolphin-emu/dolphin's release cores/dolphin/dolphin-ps5.patch is made for
LIBCHDR_COMMIT=47d794151b2b64f6aba60304e6480f4f5a2bc24b # rtissera/libchdr
dol=${DOLPHIN_SOURCE:-$HOME/dolphin}
chdr=${LIBCHDR_SOURCE:-$(dirname "$dol")/libchdr}
out=$root/build/dolphin-ps5
src=$root/build/dolphin-src
jobs=${BUILD_JOBS:-$(nproc 2>/dev/null || echo 4)}
patch_file=$root/cores/dolphin/dolphin-ps5.patch
submodules=(SFML/SFML Vulkan-Headers VulkanMemoryAllocator bzip2/bzip2 cpp-optparse/cpp-optparse enet/enet fmt/fmt
    glslang/glslang imgui/imgui implot/implot libspng/libspng lz4/lz4 minizip-ng/minizip-ng pugixml/pugixml
    rcheevos/rcheevos spirv_cross/SPIRV-Cross tinygltf/tinygltf watcher/watcher xxhash/xxHash zlib-ng/zlib-ng zstd/zstd)

# ---------------------------------------------------------------- sources
[[ -d $dol/.git ]] ||
    git clone --filter=blob:none --branch "$DOLPHIN_COMMIT" https://github.com/dolphin-emu/dolphin.git "$dol"
if [[ $DOLPHIN_COMMIT != current ]]; then
    git -C "$dol" rev-parse -q --verify "$DOLPHIN_COMMIT^{commit}" >/dev/null ||
        git -C "$dol" fetch --quiet origin tag "$DOLPHIN_COMMIT"
    if [[ $(git -C "$dol" rev-parse HEAD) != $(git -C "$dol" rev-parse "$DOLPHIN_COMMIT^{commit}") ]]; then
        git -C "$dol" -c advice.detachedHead=false checkout --quiet --detach "$DOLPHIN_COMMIT"
    fi
fi
git -C "$dol" submodule --quiet update --init --depth 1 -- "${submodules[@]/#/Externals/}"
if [[ $(git -C "$chdr" rev-parse HEAD 2>/dev/null) != "$LIBCHDR_COMMIT" ]]; then
    mkdir -p "$chdr"
    [[ -d $chdr/.git ]] || { git -C "$chdr" init -q && git -C "$chdr" remote add origin https://github.com/rtissera/libchdr.git; }
    git -C "$chdr" fetch -q --depth 1 origin "$LIBCHDR_COMMIT"
    git -C "$chdr" -c advice.detachedHead=false checkout -q FETCH_HEAD
fi

# The copy the build uses: the commit's own files (whatever else the checkout holds), its submodules, libchdr and the
# patch. Made again only when one of them changes.
version=$(git -C "$dol" describe --tags --always)
src_stamp="$(git -C "$dol" rev-parse HEAD) $LIBCHDR_COMMIT $(sha256sum <"$patch_file" | cut -c1-16)"
if [[ ! -f $src/.triforcestation-stamp || $(cat "$src/.triforcestation-stamp") != "$src_stamp" ]]; then
    echo "==> [dolphin] copying $version and applying cores/dolphin/dolphin-ps5.patch"
    rm -rf "$src"
    mkdir -p "$src"
    git -C "$dol" archive --format=tar HEAD | tar -xf - -C "$src"
    for m in "${submodules[@]}"; do
        mkdir -p "$src/Externals/$m"
        git -C "$dol/Externals/$m" archive --format=tar HEAD | tar -xf - -C "$src/Externals/$m"
    done
    mkdir -p "$src/Externals/libchdr/src" "$src/Externals/libchdr/deps"
    cp "$chdr"/src/*.c "$chdr"/src/*.h "$src/Externals/libchdr/src/"
    cp -r "$chdr/include" "$chdr/LICENSE.txt" "$src/Externals/libchdr/"
    cp -r "$chdr"/deps/lzma-* "$src/Externals/libchdr/deps/"
    patch -s -p1 -d "$src" <"$patch_file" || {
        echo "cores/dolphin/dolphin-ps5.patch doesn't apply to Dolphin $version: it needs updating for it" >&2
        exit 1
    }
    echo "$src_stamp" >"$src/.triforcestation-stamp"
fi

# ---------------------------------------------------------------- building
sdk=${PS5_PAYLOAD_SDK:-$root/.deps/native/ps5-payload-sdk}
[[ -d $sdk ]] || bash "$root/tools/setup-native-dependencies.sh" >/dev/null
# the platform layer (ps5platform/shm.h and exec.h for the emulated memory and the recompilers' code)
[[ -f $sdk/target/include/ps5platform/exec.h ]] || bash "$root/tools/fetch-radv.sh" >/dev/null
llvm=$(dirname "$(readlink -f "$(command -v llvm-ar-18 || command -v llvm-ar)")")
lld=$(command -v ld.lld-18 || command -v ld.lld)
mkdir -p "$out/bin"
for name in cc c++; do
    printf '#!/bin/sh\nexport PS5_PAYLOAD_SDK="%s" USE_CCACHE="${USE_CCACHE:-%s}"\nexec sh "%s" "$@"\n' \
        "$sdk" "$(command -v ccache >/dev/null && echo 1 || echo 0)" "$root/tooling/prospero-clang18" >"$out/bin/$name.new"
    chmod +x "$out/bin/$name.new"
    cmp -s "$out/bin/$name.new" "$out/bin/$name" && rm "$out/bin/$name.new" || mv "$out/bin/$name.new" "$out/bin/$name"
done
flags="-march=znver2 -ffunction-sections -fdata-sections"
options=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DPS5=ON
    -DCMAKE_TOOLCHAIN_FILE="$root/tools/dolphin-ps5-toolchain.cmake" -DDOLPHIN_PS5_BIN="$out/bin" -DDOLPHIN_PS5_LLVM="$llvm"
    -DCMAKE_C_FLAGS="$flags" -DCMAKE_CXX_FLAGS="-frtti $flags"
    -DUSE_SYSTEM_LIBS=OFF -DENABLE_QT=OFF -DENABLE_NOGUI=OFF -DENABLE_HEADLESS=ON -DENABLE_X11=OFF -DENABLE_EGL=OFF
    -DENABLE_CLI_TOOL=OFF -DENABLE_TESTS=OFF -DENABLE_LLVM=OFF -DENABLE_CUBEB=OFF -DENABLE_SDL=OFF -DUSE_UPNP=OFF
    -DUSE_MGBA=OFF -DUSE_DISCORD_PRESENCE=OFF -DENABLE_ANALYTICS=OFF -DENABLE_AUTOUPDATE=OFF
    -DUSE_RETRO_ACHIEVEMENTS=OFF -DENCODE_FRAMEDUMPS=OFF
    -DSTATION_CORE_DIR="$root/cores/dolphin"
    -DSTATION_LIBRETRO_INCLUDE="${LIBRETRO_INCLUDE:-$root/third_party/swanstation/dep/libretro-common/include}")
# Dolphin's CMake asks git for its version: the checkout's, not that of the repository around the copy
export GIT_DIR=$dol/.git GIT_WORK_TREE=$src GIT_OPTIONAL_LOCKS=0
stamp="$src_stamp $(printf '%s ' "${options[@]}" | sha256sum | cut -c1-16)"
if [[ ! -f $out/.stamp || $(cat "$out/.stamp") != "$stamp" || ! -f $out/cmake/build.ninja ]]; then
    rm -rf "$out/cmake"
    echo "==> [dolphin] configuring $version"
    cmake -S "$src" -B "$out/cmake" "${options[@]}" >"$out/configure.log" 2>&1 || {
        tail -30 "$out/configure.log" >&2
        echo "configuring Dolphin failed: $out/configure.log" >&2
        exit 1
    }
    echo "$stamp" >"$out/.stamp"
fi
echo "==> [dolphin] building $version ($jobs jobs)"
ninja -C "$out/cmake" -j "$jobs" dolphin-station >"$out/build.log" 2>&1 || {
    grep -E 'error|FAILED' "$out/build.log" | head -30 >&2
    echo "compiling Dolphin failed: $out/build.log" >&2
    exit 1
}

unset GIT_DIR GIT_WORK_TREE

# ---------------------------------------------------------------- one object, its symbols isolated
station=$out/cmake/Source/station-core/libdolphin-station.a
mapfile -t archives < <(find "$out/cmake" -name '*.a' ! -path "$station" | sort)
echo "==> [dolphin] isolating its symbols (${#archives[@]} libraries)"
work=$out/isolate
rm -rf "$work"
mkdir -p "$work"
"$lld" -r -o "$work/dolphin.o" --whole-archive "$station" --no-whole-archive --start-group "${archives[@]}" --end-group
"$llvm/llvm-nm" --defined-only --extern-only "$work/dolphin.o" | awk '{print $NF}' | grep -E '^retro_' | sort -u >"$work/api.txt"
grep -q '^retro_run$' "$work/api.txt" || { echo "no retro_* symbols in Dolphin's core" >&2; exit 1; }
# twice: dolphin_retro_*, and dolphin2_retro_* for the second of two linked cabinets (cores/dolphin/linked_machine.h)
sed 's/.*/& dolphin_&/' "$work/api.txt" >"$work/rename.txt"
sed 's/.*/& dolphin2_&/' "$work/api.txt" >"$work/rename2.txt"
"$llvm/llvm-objcopy" --keep-global-symbols="$work/api.txt" "$work/dolphin.o" "$work/dolphin-local.o"
"$llvm/llvm-objcopy" --redefine-syms="$work/rename.txt" "$work/dolphin-local.o" "$work/dolphin-ps5.o"
"$llvm/llvm-objcopy" --redefine-syms="$work/rename2.txt" "$work/dolphin-local.o" "$work/dolphin2-ps5.o"
rm -f "$out/libdolphin.a" "$work/dolphin.o" "$work/dolphin-local.o"
"$llvm/llvm-ar" rcs "$out/libdolphin.a" "$work/dolphin-ps5.o" "$work/dolphin2-ps5.o"
# what the archive still needs from the app (libc, libm, libc++...), to compare when the link misses something
"$llvm/llvm-nm" --undefined-only "$work/dolphin-ps5.o" | awk '{print $NF}' | sort -u >"$out/imports.txt"

# ---------------------------------------------------------------- Dolphin's own data and licences
# What a Triforce game needs of Data/Sys: the free DSP and font ROMs, the shaders, the list of games' names, the font of
# its messages. (Its other settings are the GameCube's and the Wii's games'.)
sys=$root/systems/triforce/assets/dolphin-sys
rm -rf "$sys"
mkdir -p "$sys/Resources"
cp -r "$src/Data/Sys/GC" "$src/Data/Sys/Shaders" "$src/Data/Sys/triforcetdb-en.txt" "$src/Data/Sys/codehandler.bin" "$sys/"
cp "$src"/Data/Sys/Resources/OSD_Font* "$sys/Resources/"
# what Dolphin sets for a game (F-Zero AX needs FPRF): the Triforce games' IDs end in Sega's 6E or Namco's 82
mkdir -p "$sys/GameSettings"
cp "$src"/Data/Sys/GameSettings/G??[EJPW]6E.ini "$src"/Data/Sys/GameSettings/G??[EJPW]82.ini "$sys/GameSettings/"
# the drawing states seen in a game on a PC (Dolphin's uidcache files joined, each named by the ID's first three letters):
# their shaders are made as the game starts (ShaderCache::LoadPipelineUIDCache)
mkdir -p "$sys/PipelineUids"
cp "$root"/cores/dolphin/pipeline-uids/*.uidcache "$sys/PipelineUids/"
mkdir -p "$out/licenses"
cp "$src/COPYING" "$out/licenses/"
{
    for f in "$src"/LICENSES/*.txt; do
        printf '======== %s\n\n' "$(basename "$f")"
        cat "$f"
        printf '\n\n'
    done
    for m in libchdr "${submodules[@]}"; do
        for f in "$src/Externals/$m"/{LICENSE*,COPYING*,License.txt,license.*,docs/LICENSE*}; do
            [[ -f $f ]] || continue
            printf '======== %s: %s\n\n' "${m%%/*}" "$(basename "$f")"
            cat "$f"
            printf '\n\n'
        done
    done
} >"$out/licenses/LICENSES.txt"
echo "==> [dolphin] $(wc -l <"$work/api.txt") functions as dolphin_retro_*, $(wc -l <"$out/imports.txt") imports"
echo "==> [dolphin] $out/libdolphin.a ($(du -h "$out/libdolphin.a" | cut -f1))"
