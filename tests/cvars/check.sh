#!/bin/bash
# Compares gpl-defrag's cvars with DeFRaG 1.91.31's (tests/cvars/defrag-1.91.31.tsv): headless, muted.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
#
# Usage: tests/cvars/check.sh <folder that holds baseq3> <DeFRaG folder with maps>
# Needs make -C engine first. Writes tests/work/cvars-report.md; exits 1 while anything differs.
set -uo pipefail

Q3=${1:?usage: check.sh <folder that holds baseq3> <DeFRaG folder with maps>}
DF=${2:?usage: check.sh <folder that holds baseq3> <DeFRaG folder with maps>}
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BIN=$ROOT/engine/build/release-linux-x86_64/gpl-defrag.x64

"$ROOT/tests/cvars/run-cvarlist.sh" "$ROOT/tests/work/gpl-defrag.log" "$BIN" \
	+set fs_q3path "$Q3" +set fs_mapspath "$DF" +set cl_renderer opengl || exit 2
python3 -I "$ROOT/tests/cvars/cvars.py" compare "$ROOT/tests/cvars/defrag-1.91.31.tsv" \
	"$ROOT/tests/work/gpl-defrag.log" "$ROOT/tests/work/cvars-report.md"
