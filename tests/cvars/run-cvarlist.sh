#!/bin/bash
# Starts a client on st1, headless and muted, and writes its console log with cvarlist and cvar_modified.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
#
# Usage: tests/cvars/run-cvarlist.sh <out.log> <client binary> [engine arguments...]
# A fresh home folder under tests/work, no player config (+safe). The run is started with setsid under
# scripts/headless.sh, its process group is killed after 60 s at most, and pgrep checks that nothing is left.
set -uo pipefail

OUT=${1:?usage: run-cvarlist.sh <out.log> <client binary> [engine arguments...]}
BIN=${2:?usage: run-cvarlist.sh <out.log> <client binary> [engine arguments...]}
shift 2
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$ROOT/tests/work"
HOMEDIR=$(mktemp -d "$ROOT/tests/work/cvarlist-home.XXXXXX")
NAME=$(basename "$BIN")

cd "$(dirname "$BIN")" || exit 1
setsid "$ROOT/scripts/headless.sh" "./$NAME" +safe "$@" \
	+set fs_homepath "$HOMEDIR" +set s_initsound 0 +set r_mode -1 +set r_customwidth 640 \
	+set r_customheight 480 +set r_fullscreen 0 +set logfile 2 +set sv_pure 0 \
	+map st1 +wait 500 +cvarlist +cvar_modified +wait 10 +quit >"$HOMEDIR/stdout.log" 2>&1 &
PG=$!
for _ in $(seq 120); do
	kill -0 "$PG" 2>/dev/null || break
	sleep 0.5
done
if kill -0 "$PG" 2>/dev/null; then
	kill -TERM -- "-$PG" 2>/dev/null
	sleep 1
	kill -KILL -- "-$PG" 2>/dev/null
	echo "run-cvarlist: timed out, killed" >&2
fi
wait "$PG" 2>/dev/null

# By process group (setsid made the run its leader) and by exact name: never by full command line, which would match
# this script's own arguments.
if pgrep -g "$PG" >/dev/null || pgrep -x "${NAME:0:15}" >/dev/null; then
	pgrep -a -g "$PG" >&2
	pgrep -a -x "${NAME:0:15}" >&2
	echo "run-cvarlist: a test process is left" >&2
	exit 1
fi
LOG=$(find "$HOMEDIR" -name qconsole.log | head -n 1)
if [ -z "$LOG" ] || ! grep -q "total cvars" "$LOG"; then
	echo "run-cvarlist: no cvarlist in the console log; see $HOMEDIR/stdout.log" >&2
	exit 1
fi
cp "$LOG" "$OUT"
