#!/bin/bash
# Builds the test-only oDFe that runs DeFRaG as the reference for the parity checks
# (claude-notes/physics-parity.md). Never shipped, packaged or installed; none of its code goes into gpl-defrag.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
#
# Usage: tests/odfe/build.sh <oDFe clone>
# The clone is only read: the pinned commit is exported with git archive into tests/work/odfe/src and built there.
# Prints the build folder.
set -euo pipefail

COMMIT=7da03278
CLONE=${1:?usage: tests/odfe/build.sh <oDFe clone>}
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
WORK=$ROOT/tests/work/odfe

rm -rf "$WORK/src"
mkdir -p "$WORK/src"
GIT_OPTIONAL_LOCKS=0 git -C "$CLONE" archive "$COMMIT" | tar -x -C "$WORK/src"

# GCC 14 made incompatible pointer types an error, and cl_hud_snap.c at this commit has some: keep them warnings.
make -C "$WORK/src" -j"$(nproc)" release USE_CURL=0 USE_VULKAN=0 USE_VULKAN_API=0 \
	CC="gcc -Wno-error=incompatible-pointer-types" >"$WORK/build.log" 2>&1 \
	|| { tail -20 "$WORK/build.log" >&2; exit 1; }
echo "$WORK/src/build/release-linux-x86_64"
