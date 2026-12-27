#!/usr/bin/env python3
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
"""Plays demos from start to end in the headless, muted client: Quake 3 and its mods, DeFRaG, Quake Live, QPub.

    tests/demos/run.py [--build DIR] [--stand-in FILE.bsp] [--speed N] [--jobs N] [--shots N] [--keep DIR] DEMO...

A demo passes when it reaches its end and nothing reports an error, a crash or a sanitizer finding. A demo whose map
is not in GPLDEFRAG_Q3PATH's baseq3 or GPLDEFRAG_MAPSPATH must stop with the message that names the map; with
--stand-in it then plays inside that map instead, which checks everything but how it looks. --shots takes that many
screenshots of each demo, --keep keeps them and the consoles. Demos and game data are read where they are.
"""
import argparse
import concurrent.futures
import glob
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import zipfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
Q3 = os.environ.get("GPLDEFRAG_Q3PATH", "/home/kevin/my_stuff/q3files/mods/defrag")
MAPS = os.environ.get("GPLDEFRAG_MAPSPATH", os.path.expanduser("~/.q3a/defrag"))
GAME = "gpl-defrag"
MISSING = re.compile(r"This demo needs maps/(.+?)\.bsp, which is not installed")
BAD = re.compile(r"^(ERROR:.*|\*+ERROR\*+.*|.*Received signal (?!15).*|.*Unknown client game command.*|.*AddressSanitizer.*"
                 r"|.*runtime error:.*|.*Demo file was truncated.*)$", re.M)


def play(a, demo, home, stand_in):
    game = os.path.join(home, GAME)
    os.makedirs(os.path.join(game, "demos"), exist_ok=True)
    name = "test" + os.path.splitext(demo)[1]
    target = os.path.join(game, "demos", name)
    if not os.path.exists(target):
        os.symlink(os.path.abspath(demo), target)
    maps = MAPS
    if stand_in:
        folder = os.path.join(home, "maps")
        os.makedirs(folder, exist_ok=True)
        with zipfile.ZipFile(os.path.join(folder, "standin.pk3"), "w") as z:
            z.write(a.stand_in, "maps/%s.bsp" % stand_in.lower())
        maps = folder
    lines = ["set nextdemo \"echo DEMOTEST END; quit\"", "set timescale %s" % a.speed, "demo %s" % name]
    for i in range(a.shots):
        lines += ["wait %d" % a.shot_wait, "screenshotJPEG demo-%d" % (i + 1)]
    with open(os.path.join(game, "demotest.cfg"), "w") as f:
        f.write("\n".join(lines) + "\n")

    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY")}
    env.update(HOME=home, ASAN_OPTIONS="detect_leaks=0:halt_on_error=1", UBSAN_OPTIONS="print_stacktrace=1")
    cmd = [os.path.join(ROOT, "scripts", "headless.sh"), os.path.join(a.build, "gpl-defrag.x64")]
    for k, v in (("fs_homepath", home), ("fs_q3path", Q3), ("fs_mapspath", maps), ("ttycon", 0), ("s_initsound", 0),
                 ("com_introplayed", 1), ("cl_renderer", "opengl"), ("r_mode", -1), ("r_customWidth", a.size[0]),
                 ("r_customHeight", a.size[1]), ("r_fullscreen", 0), ("in_nograb", 1), ("com_maxfps", 0),
                 ("com_maxfpsUnfocused", 0), ("com_maxfpsMinimized", 0), ("cg_shud", 1)):
        cmd += ["+set", k, str(v)]
    cmd += ["+exec", "demotest.cfg"]
    out = os.path.join(home, "console.log")
    with open(out, "wb") as log:
        p = subprocess.Popen(cmd, cwd=a.build, env=env, stdin=subprocess.DEVNULL, stdout=log,
                             stderr=subprocess.STDOUT, start_new_session=True)
        # an error drops the client to the menu, where it would wait
        end = time.time() + a.timeout
        code = None
        while code is None and time.time() < end:
            time.sleep(0.5)
            code = p.poll()
            with open(out, encoding="utf-8", errors="replace") as f:
                if BAD.search(f.read()):
                    time.sleep(1)
                    break
        for sig in (signal.SIGTERM, signal.SIGKILL):
            try:
                os.killpg(p.pid, sig)
            except ProcessLookupError:
                break
            time.sleep(0.5)
        p.wait()
    with open(out, encoding="utf-8", errors="replace") as f:
        return code, f.read()


def test(a, demo, work):
    home = tempfile.mkdtemp(prefix="demo-", dir=work)
    start = time.time()
    code, text = play(a, demo, home, None)
    note = ""
    missing = MISSING.search(text)
    if missing:
        if not a.stand_in:
            return "skip  ", demo, "needs the map " + missing.group(1), home
        note = ", in a stand-in for " + missing.group(1)
        code, text = play(a, demo, home, missing.group(1))
    bad = BAD.search(text)
    if bad:
        return "FAILED", demo, bad.group(0)[:200] + note, home
    if code != 0 or "DEMOTEST END" not in text:
        return "FAILED", demo, "did not reach its end (exit %s)%s" % (code, note), home
    return "ok    ", demo, "%d s%s" % (time.time() - start, note), home


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("demos", nargs="+")
    ap.add_argument("--build", default=os.path.join(ROOT, "engine", "build", "release-linux-x86_64"))
    ap.add_argument("--stand-in")
    ap.add_argument("--speed", default="10")
    ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--shots", type=int, default=0)
    ap.add_argument("--shot-wait", type=int, default=400)
    ap.add_argument("--size", type=lambda s: s.split("x"), default=["320", "240"])
    ap.add_argument("--timeout", type=int, default=600)
    ap.add_argument("--keep")
    a = ap.parse_args()
    a.build = os.path.abspath(a.build)
    if not os.path.exists(os.path.join(Q3, "baseq3", "pak0.pk3")):
        sys.exit("demos: no baseq3/pak0.pk3 in %s (set GPLDEFRAG_Q3PATH)" % Q3)
    work = os.path.abspath(a.keep) if a.keep else tempfile.mkdtemp(prefix="gpl-defrag-demos-")
    os.makedirs(work, exist_ok=True)
    failed = 0
    try:
        with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
            for state, demo, note, home in pool.map(lambda d: test(a, d, work), a.demos):
                print("%s %s: %s" % (state, os.path.basename(demo), note), flush=True)
                failed += state == "FAILED"
                if a.keep:
                    for shot in glob.glob(os.path.join(home, "*", "screenshots", "*.jpg")):
                        shutil.copy(shot, os.path.join(work, os.path.basename(demo) + "-" + os.path.basename(shot)))
    finally:
        if not a.keep:
            shutil.rmtree(work, ignore_errors=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
