#!/usr/bin/env python3
# gpl-defrag CGAZ check. Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
"""Draw the CGAZ and snap HUDs (mdd_cgaz*, mdd_snap*) headless and check that its zones are on screen where proxymod puts them.

    tests/cgaz/run.py [--build DIR] [--keep]

The client runs under scripts/headless.sh, muted, at 1280x720 and 125 fps, on st1, VQ3 then CPM. In each it stands,
runs forward while turning, jumps and strafes in the air, and takes a screenshot of each; the zones are drawn in four
opaque colours, so the bar's row (mdd_cgaz_yh, in proxymod's units: y * width / 640) can be counted colour by colour.
The snap zones are checked the same way on
their own row, in two alternating colours. A last shot with both off must have none. Then hostile values in every mdd_ cvar must not stop it.

The player's Quake 3 data (GPLDEFRAG_Q3PATH) and DeFRaG maps (GPLDEFRAG_MAPSPATH) are read where they are
installed, as tests/memory/run.py does. Screenshots are kept in engine/build/cgaz/ with --keep.
"""
import argparse
import glob
import os
import shutil
import signal
import subprocess
import sys
import tempfile
import time

from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
Q3 = os.environ.get("GPLDEFRAG_Q3PATH", "/home/kevin/my_stuff/q3files/mods/defrag")
MAPS = os.environ.get("GPLDEFRAG_MAPSPATH", os.path.expanduser("~/.q3a/defrag"))
WIDTH, HEIGHT = 1280, 720
Y, H = 180, 8
SNAP_Y, SNAP_H = 150, 6
SNAP_COLOURS = {"def": (255, 0, 255), "alt": (255, 255, 0)}
COLOURS = {"none": (0, 0, 255), "partial": (0, 255, 0), "full": (0, 255, 255), "turn": (255, 0, 0)}
# which zones each state must show at least MIN_PIXELS of
EXPECT = {"stand": {"full"}, "run": {"partial", "full"}, "air": {"full"}}
# moving, at least two kinds of zone show; which ones in the air depends on the speed (below 320 ups there is no
# partial zone, above it no turn zone near the view)
KINDS = {"stand": 1, "run": 2, "air": 2}
MIN_PIXELS = 4


def script():
    lines = ["set g_doWarmup 0", "set com_maxfps 125", "set cg_fov 90", "set cg_fovAdjust 0",
             "set mdd_cgaz 0b1", "set mdd_cgaz_trueness 0b110", "set mdd_cgaz_yh \"%d %d\"" % (Y, H),
             "set mdd_cgaz_rgbaNoAccel \"0 0 1 1\"", "set mdd_cgaz_rgbaPartialAccel \"0 1 0 1\"",
             "set mdd_cgaz_rgbaFullAccel \"0 1 1 1\"", "set mdd_cgaz_rgbaTurnZone \"1 0 0 1\"",
             "set mdd_snap 0b1", "set mdd_snap_yh \"%d %d\"" % (SNAP_Y, SNAP_H), "set mdd_snap_def_rgba \"1 0 1 1\"",
             "set mdd_snap_alt_rgba \"1 1 0 1\""]
    for mode in (0, 1):
        tag = ("vq3", "cpm")[mode]
        lines += ["set df_promode %d" % mode, "map st1", "wait 500",
                  "set mdd_cgaz_min_speed 0", "wait 20", "screenshotJPEG cgaz-%s-stand" % tag,
                  "set mdd_cgaz_min_speed 1", "+forward", "+left", "wait 150", "screenshotJPEG cgaz-%s-run" % tag,
                  "+moveup", "+moveright", "wait 25", "screenshotJPEG cgaz-%s-air" % tag,
                  "-moveup", "-moveright", "-left", "-forward", "wait 100"]
    lines += ["set mdd_cgaz_min_speed 0", "set mdd_cgaz 0", "set mdd_snap 0", "wait 20", "screenshotJPEG cgaz-off"]
    # hostile values: none of them may stop the client
    for v in ("nan", "inf", "-inf", "1e99", "-1e99", "0b", "0x", "0b" + "1" * 80, "9" * 80, "x" * 300, "\"\""):
        lines += ["set mdd_cgaz 1", "set mdd_cgaz_trueness %s" % v, "set mdd_cgaz_min_speed %s" % v,
                  "set mdd_cgaz_yh \"%s %s\"" % (v, v), "set mdd_cgaz_rgbaTurnZone \"%s %s %s %s\"" % (v, v, v, v),
                  "set mdd_fov %s" % v, "set mdd_projection %s" % v, "set mdd_snap %s" % v,
                  "set mdd_snap_scale %s" % v, "set mdd_snap_trueness %s" % v, "set mdd_snap_yh \"%s %s\"" % (v, v),
                  "set mdd_snap_def_rgba \"%s %s %s %s\"" % (v, v, v, v), "+forward", "wait 10", "-forward"]
    for b in ("0b11111", "0b01000", "0b10000", "0b00110"):
        lines += ["set mdd_snap %s" % b, "set mdd_snap_scale 1", "set mdd_snap_trueness 0b111", "+forward", "+moveup",
                  "wait 10", "-moveup", "-forward"]
    for p in (0, 1, 2, 3, -1):
        lines += ["set mdd_fov 0", "set mdd_cgaz_yh \"180 8\"", "set mdd_projection %d" % p, "+forward", "wait 10",
                  "-forward"]
    lines += ["set mdd_fov 400", "wait 10", "set mdd_fov 179.9", "set mdd_projection 0", "wait 10",
              "disconnect", "wait 50", "quit"]
    return "\n".join(lines) + "\n"


def count(path, y=Y, h=H, colours=COLOURS):
    """Pixels of each zone colour on the bar's row."""
    img = Image.open(path).convert("RGB")
    scale = img.width / 640.0
    row = int((y + h / 2.0) * scale)
    counts = dict.fromkeys(colours, 0)
    for x in range(img.width):
        px = img.getpixel((x, row))
        for name, c in colours.items():
            if all(abs(a - b) <= 48 for a, b in zip(px, c)):
                counts[name] += 1
    return counts


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", default=os.path.join(ROOT, "engine", "build", "release-linux-x86_64"))
    ap.add_argument("--keep", action="store_true")
    a = ap.parse_args()
    client = os.path.join(os.path.abspath(a.build), "gpl-defrag.x64")
    if not os.path.exists(client):
        sys.exit("cgaz: %s is missing (make -C engine builds it)" % client)
    if not os.path.exists(os.path.join(MAPS, "st1.pk3")):
        sys.exit("cgaz: no st1.pk3 in %s (set GPLDEFRAG_MAPSPATH)" % MAPS)
    work = os.path.join(ROOT, "engine", "build", "cgaz") if a.keep else tempfile.mkdtemp(prefix="gpl-defrag-cgaz-")
    if a.keep and os.path.isdir(work):
        shutil.rmtree(work)
    home = os.path.join(work, "home")
    os.makedirs(os.path.join(home, "gpl-defrag"))
    with open(os.path.join(home, "gpl-defrag", "cgaz.cfg"), "w") as f:
        f.write(script())
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY")}
    env["HOME"] = home
    cmd = [os.path.join(ROOT, "scripts", "headless.sh"), client, "+set", "fs_homepath", home,
           "+set", "fs_q3path", Q3, "+set", "fs_mapspath", MAPS, "+set", "sv_pure", "0", "+set", "ttycon", "0",
           "+set", "s_initsound", "0", "+set", "com_introplayed", "1", "+set", "r_mode", "-1",
           "+set", "r_customWidth", str(WIDTH), "+set", "r_customHeight", str(HEIGHT), "+set", "r_fullscreen", "0",
           "+set", "in_nograb", "1", "+set", "net_port", "27992", "+exec", "cgaz.cfg"]
    ok = True
    try:
        with open(os.path.join(work, "console.log"), "wb") as log:
            p = subprocess.Popen(cmd, cwd=os.path.dirname(client), env=env, stdin=subprocess.DEVNULL, stdout=log,
                                 stderr=subprocess.STDOUT, start_new_session=True)
            try:
                code = p.wait(timeout=300)
            except subprocess.TimeoutExpired:
                code = None
            for sig in (signal.SIGTERM, signal.SIGKILL):
                try:
                    os.killpg(p.pid, sig)
                except ProcessLookupError:
                    break
                time.sleep(1)
            if code is None:
                p.wait()
        left = subprocess.run(["pgrep", "-g", str(p.pid)], stdout=subprocess.PIPE, check=False).stdout.split()
        if code != 0 or left:
            ok = False
            print("FAILED client: %s%s" % ("exit %s" % code if code is not None else "did not quit",
                                          ", processes left" if left else ""))
        shots = {os.path.basename(s)[5:-4]: s for s in glob.glob(os.path.join(home, "*", "screenshots", "cgaz-*.jpg"))}
        for tag in ("vq3", "cpm"):
            for state, want in EXPECT.items():
                name = "%s-%s" % (tag, state)
                if name not in shots:
                    ok = False
                    print("FAILED %-10s no screenshot" % name)
                    continue
                c = count(shots[name])
                good = all(c[z] >= MIN_PIXELS for z in want) and \
                    sum(n >= MIN_PIXELS for n in c.values()) >= KINDS[state]
                ok &= good
                print("%s %-10s %s" % ("ok    " if good else "FAILED", name,
                                       " ".join("%s %d" % (z, n) for z, n in c.items())))
                if state != "stand":	# the snap zones, alternating colours
                    c = count(shots[name], SNAP_Y, SNAP_H, SNAP_COLOURS)
                    good = all(n >= MIN_PIXELS for n in c.values())
                    ok &= good
                    print("%s %-10s snap %s" % ("ok    " if good else "FAILED", name,
                                                 " ".join("%s %d" % i for i in c.items())))
        if "off" in shots:
            c = count(shots["off"])
            good = sum(c.values()) + sum(count(shots["off"], SNAP_Y, SNAP_H, SNAP_COLOURS).values()) < MIN_PIXELS * 4
            ok &= good
            print("%s %-10s %s" % ("ok    " if good else "FAILED", "off", " ".join("%s %d" % i for i in c.items())))
        else:
            ok = False
            print("FAILED off        no screenshot")
    finally:
        if not a.keep:
            shutil.rmtree(work, ignore_errors=True)
    print("cgaz: %s" % ("ok" if ok else "FAILED"))
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
