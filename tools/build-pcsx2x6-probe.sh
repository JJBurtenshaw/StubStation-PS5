#!/usr/bin/env bash
# pcsx2x6-probe (cores/pcsx2x6/probe/pcsx2x6_probe.c): what PCSX2X6's memory needs of the PS5, a payload for the
# console's ELF loader (port 9021): dist/pcsx2x6-probe.elf. docs/SYSTEM246.md, step 1.
#   bash tools/build-pcsx2x6-probe.sh && nc -q 1 <PS5 IP> 9021 < dist/pcsx2x6-probe.elf
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
sdk="${PS5_PAYLOAD_SDK:-$root/.deps/native/ps5-payload-sdk}"
[[ -x $sdk/bin/prospero-clang ]] || bash "$root/tools/setup-native-dependencies.sh" >/dev/null
[[ -f $sdk/target/lib/libps5platform.a ]] || bash "$root/tools/fetch-radv.sh" # (the SDK's platform layer comes with it)
mkdir -p "$root/dist"
"$sdk/bin/prospero-clang" -std=gnu11 -O2 -Wall -Wextra -o "$root/dist/pcsx2x6-probe.elf" \
    "$root/cores/pcsx2x6/probe/pcsx2x6_probe.c" -L"$sdk/target/lib" -lps5platform
ls -l "$root/dist/pcsx2x6-probe.elf"
