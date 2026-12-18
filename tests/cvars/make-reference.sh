#!/bin/bash
# Regenerates tests/cvars/defrag-1.91.31.tsv: base DeFRaG 1.91.31 run in the test-only oDFe, headless and muted.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
#
# Usage: tests/cvars/make-reference.sh <oDFe build folder> <folder that holds baseq3> <DeFRaG folder>
# The oDFe build folder is what tests/odfe/build.sh prints. Only Quake 3's pak0-8, DeFRaG's own pk3s and st1.pk3 are
# linked into a base folder under tests/work: no player config, no add-on pk3, no proxymod. Nothing is copied.
set -euo pipefail

ODFE=${1:?usage: make-reference.sh <oDFe build folder> <folder that holds baseq3> <DeFRaG folder>}
Q3=${2:?usage: make-reference.sh <oDFe build folder> <folder that holds baseq3> <DeFRaG folder>}
DF=${3:?usage: make-reference.sh <oDFe build folder> <folder that holds baseq3> <DeFRaG folder>}
ODFE=$(cd "$ODFE" && pwd)
Q3=$(cd "$Q3" && pwd)
DF=$(cd "$DF" && pwd)
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BASE=$ROOT/tests/work/defrag-base

rm -rf "$BASE"
mkdir -p "$BASE/baseq3" "$BASE/defrag"
for i in 0 1 2 3 4 5 6 7 8; do
	ln -s "$Q3/baseq3/pak$i.pk3" "$BASE/baseq3/"
done
for f in zz-defrag_fix_mapscripts_190 zz-defrag_fix_shaders_190 zz-defrag_media_190 zz-defrag_media_191 \
		zz-defrag_vm_191 st1; do
	ln -s "$DF/$f.pk3" "$BASE/defrag/"
done
ln -s "$ODFE/oDFe_opengl_x86_64.so" "$BASE/"

"$ROOT/tests/cvars/run-cvarlist.sh" "$ROOT/tests/work/defrag.log" "$ODFE/oDFe.x64" \
	+set fs_basepath "$BASE" +set fs_game defrag +set cl_renderer opengl +set com_introplayed 1
python3 -I "$ROOT/tests/cvars/cvars.py" reference "$ROOT/tests/work/defrag.log" "$DF/zz-defrag_vm_191.pk3" \
	>"$ROOT/tests/cvars/defrag-1.91.31.tsv"
echo "tests/cvars/defrag-1.91.31.tsv: $(grep -vc '^#' "$ROOT/tests/cvars/defrag-1.91.31.tsv") cvars"
