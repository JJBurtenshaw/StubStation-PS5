#!/usr/bin/env bash
# TriforceStation - writes cores/dolphin/dolphin-ps5.patch from a checkout of Dolphin whose working tree holds our
# changes (made on DOLPHIN_COMMIT of tools/build-dolphin.sh): every changed and new file, without libchdr's own sources,
# which tools/build-dolphin.sh fetches.
#   cores/dolphin/export-patch.sh ~/dolphin-work
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
src=${1:?a checkout of Dolphin with the changes}
index=$(mktemp)
trap 'rm -f "$index"' EXIT
cp "$(git -C "$src" rev-parse --absolute-git-dir)/index" "$index"
export GIT_INDEX_FILE=$index # (the checkout's own index stays as it is)
git -C "$src" add -A -- . ':!Externals/libchdr'
git -C "$src" add -- Externals/libchdr/CMakeLists.txt
git -C "$src" diff --cached --ignore-submodules=all HEAD >"$here/dolphin-ps5.patch"
echo "$here/dolphin-ps5.patch: $(grep -c '^diff --git' "$here/dolphin-ps5.patch") files, $(wc -l <"$here/dolphin-ps5.patch") lines"
