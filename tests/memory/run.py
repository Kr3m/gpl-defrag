#!/usr/bin/env python3
# gpl-defrag memory sweep, from NOTQ3L's tests/memory/run.py. Copyright (C) 2026 Kevin Remisoski (Kr3m).
# GPL-2.0-or-later.
"""The programs themselves under AddressSanitizer, UBSan and LeakSanitizer (`make -C engine SANITIZE=1 release` first).

    tests/memory/run.py [--build DIR] [--only server,client] [--keep]

server  The dedicated server on DeFRaG maps: map changes, restarts, VQ3 and CPM, then hostile console input
        (unclosed '[' and '?' past the end in filters, long filters and values, bad paths and names).
client  The client under scripts/headless.sh on each renderer it has (OpenGL on Mesa, Vulkan on lavapipe), muted:
        two maps drawn with the SuperHUD, CGAZ and the snap HUD, its reloads, a missing and hostile HUD names, a bad style, toggles,
        +shudkey, the classic HUD, then disconnect and quit.

The player's Quake 3 data (GPLDEFRAG_Q3PATH, a folder that holds baseq3/pak0.pk3) and DeFRaG maps
(GPLDEFRAG_MAPSPATH) are read where they are installed; nothing of them is copied. Each program runs in its own
process group, which is killed after the run; a run passes when no program wrote a sanitizer report, each one quit
by itself and nothing of its group is left. Reports are kept in engine/build/memsweep/ with --keep.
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

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
Q3 = os.environ.get("GPLDEFRAG_Q3PATH", "/home/kevin/my_stuff/q3files/mods/defrag")
MAPS = os.environ.get("GPLDEFRAG_MAPSPATH", os.path.expanduser("~/.q3a/defrag"))
LAVAPIPE = "/usr/share/vulkan/icd.d/lvp_icd.json"
GAME = "gpl-defrag"
MAPLIST = ["st1", "coldrun", "palmslane", "kool_rif01"]

FILTERS = ["????x", "[a", "[a-", "[a-z", "*[abc", "*?*[[x", "x]]", "[[", "?", "*", "a*?[b-", "[]", "[-]"]


def hostile():
    lines = []
    for f in FILTERS:
        lines += ["cvarlist %s" % f, "cmdlist %s" % f, "dir maps %s" % f, "fdir %s" % f]
    lines += ["cvarlist " + "*x" * 400, "cvarlist " + "[" * 900, "cvarlist " + "?" * 900,
              "set memsweep_long " + "x" * 1000, "set " + "y" * 600 + " 1", "map " + "z" * 300,
              "map ../../../etc/passwd", "exec ../../memsweep", "exec " + "w" * 500, "vstr memsweep_long",
              "devmap nosuchmap", "kick " + "k" * 600, "callvote map " + "v" * 500, "status", "serverinfo",
              "systeminfo"]
    return lines


def available_maps():
    return [m for m in MAPLIST if os.path.exists(os.path.join(MAPS, m + ".pk3"))]


def server_script(maps):
    lines = ["set g_doWarmup 0", "set g_inactivity 0"]
    for n, m in enumerate(maps):
        lines += ["set df_promode %d" % (n & 1), "map %s" % m, "wait 1500"]
        if n == 0:
            lines += ["map_restart", "wait 500"]
    lines += hostile()
    lines += ["map %s" % maps[0], "wait 500", "quit"]
    return "\n".join(lines) + "\n"


def client_script(maps):
    hud = ["ch_file nosuchhud", "wait 100", "ch_file ../../../etc/passwd", "wait 100", "ch_file " + "h" * 300,
           "wait 100", "ch_file defrag", "wait 100", "cg_shudStyle 9", "wait 100", "cg_shudStyle -3", "wait 100",
           "cg_shud 0", "wait 200", "cg_shud 1", "wait 100", "reloadHUD", "+shudkey1", "wait 50", "-shudkey1",
           "+shudchat", "wait 50", "-shudchat", "say memsweep ^1colour ^^ %s %n", "wait 100", "cg_dynamicmem"]
    # CGAZ and the snap HUD: drawn while moving, then hostile values in their cvars
    hud += ["set mdd_cgaz 1", "set mdd_cgaz_min_speed 0", "set mdd_snap 0b11111", "set mdd_snap_trueness 0b111", "+forward", "+left", "wait 100", "+moveup", "+moveright",
            "wait 30", "-moveup", "-moveright", "-left", "-forward"]
    for v in ("nan", "inf", "-1e99", "0b" + "1" * 80, "9" * 80, "x" * 300):
        hud += ["set mdd_cgaz_trueness %s" % v, "set mdd_cgaz_min_speed %s" % v, "set mdd_cgaz_yh \"%s %s\"" % (v, v),
                "set mdd_cgaz_rgbaTurnZone \"%s %s %s %s\"" % (v, v, v, v), "set mdd_fov %s" % v,
                "set mdd_projection %s" % v, "set mdd_snap %s" % v, "set mdd_snap_scale %s" % v,
                "set mdd_snap_yh \"%s %s\"" % (v, v), "+forward", "wait 10", "-forward"]
    hud += ["set mdd_snap 0b00011", "set mdd_snap_scale 1", "set mdd_snap_yh \"176 4\"", "set mdd_fov 0", "set mdd_projection 0", "set mdd_cgaz_yh \"180 8\"", "set mdd_cgaz_trueness 0b110",
            "set mdd_cgaz_min_speed 1"]
    lines = ["set g_doWarmup 0", "set cg_shud 1", "map %s" % maps[0], "wait 600", "screenshotJPEG memsweep-1",
             "wait 30"] + hud
    if len(maps) > 1:
        lines += ["map %s" % maps[1], "wait 600", "screenshotJPEG memsweep-2", "wait 30", "reloadHUD",
                  "cg_dynamicmem"]
    lines += ["cvarlist ????x", "cvarlist [a", "disconnect", "wait 100", "quit"]
    return "\n".join(lines) + "\n"


def reports(logdir):
    found = []
    for p in sorted(glob.glob(os.path.join(logdir, "*"))):
        with open(p, encoding="utf-8", errors="replace") as f:
            text = f.read()
        if text.strip():
            found.append((p, text))
    return found


def group_left(pgid):
    r = subprocess.run(["pgrep", "-g", str(pgid)], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False)
    return r.stdout.decode().split()


def run(name, cmd, cwd, logdir, env, timeout, out):
    os.makedirs(logdir, exist_ok=True)
    env = dict(env)
    env["ASAN_OPTIONS"] = "detect_leaks=1:halt_on_error=1:check_initialization_order=1:strict_init_order=1:" \
                          "log_path=%s/asan" % logdir
    env["UBSAN_OPTIONS"] = "print_stacktrace=1:halt_on_error=1:log_path=%s/ubsan" % logdir
    env["LSAN_OPTIONS"] = "suppressions=%s:print_suppressions=0" % os.path.join(ROOT, "tests", "memory", "lsan.supp")
    start = time.time()
    with open(out, "wb") as log:
        p = subprocess.Popen(cmd, cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                             start_new_session=True)
        try:
            code = p.wait(timeout=timeout)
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
    left = group_left(p.pid)
    found = reports(logdir)
    ok = code == 0 and not found and not left
    print("%s %-28s %s, %d s%s%s" % ("ok    " if ok else "FAILED", name,
                                      "exit %s" % code if code is not None else "did not quit in %d s" % timeout,
                                      time.time() - start, ", %d sanitizer report(s)" % len(found) if found else "",
                                      ", processes left: %s" % " ".join(left) if left else ""))
    for path, text in found:
        print("    %s\n%s" % (path, "\n".join("    " + l for l in text.splitlines()[:60])))
    if code not in (0, None) and not found:
        with open(out, encoding="utf-8", errors="replace") as f:
            print("\n".join("    " + l for l in f.read().splitlines()[-25:]))
    return ok


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", default=os.path.join(ROOT, "engine", "build", "sanitize", "release-linux-x86_64"))
    ap.add_argument("--only", default="server,client")
    ap.add_argument("--keep", action="store_true")
    a = ap.parse_args()
    parts = a.only.split(",")
    build = os.path.abspath(a.build)
    ded, client = os.path.join(build, "gpl-defrag.ded.x64"), os.path.join(build, "gpl-defrag.x64")
    if not os.path.exists(ded):
        sys.exit("memsweep: %s is missing (make -C engine SANITIZE=1 -j$(nproc) release builds it)" % ded)
    if not os.path.exists(os.path.join(Q3, "baseq3", "pak0.pk3")):
        sys.exit("memsweep: no baseq3/pak0.pk3 in %s (set GPLDEFRAG_Q3PATH)" % Q3)
    maps = available_maps()
    if not maps:
        sys.exit("memsweep: none of %s in %s (set GPLDEFRAG_MAPSPATH)" % (", ".join(MAPLIST), MAPS))
    work = os.path.join(ROOT, "engine", "build", "memsweep") if a.keep else tempfile.mkdtemp(prefix="gpl-defrag-memsweep-")
    if a.keep and os.path.isdir(work):
        shutil.rmtree(work)
    os.makedirs(work, exist_ok=True)
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY")}
    common = ["+set", "fs_q3path", Q3, "+set", "fs_mapspath", MAPS, "+set", "sv_pure", "0", "+set", "ttycon", "0"]
    results = []
    try:
        if "server" in parts:
            home = os.path.join(work, "server")
            os.makedirs(os.path.join(home, GAME))
            with open(os.path.join(home, GAME, "memsweep.cfg"), "w") as f:
                f.write(server_script(maps))
            results.append(run("server", [ded, "+set", "dedicated", "1", "+set", "fs_homepath", home]
                               + common + ["+set", "net_port", "27990", "+set", "bot_enable", "0",
                                           "+exec", "memsweep.cfg"],
                               build, os.path.join(home, "reports"), dict(env, HOME=home), 1800,
                               os.path.join(home, "console.log")))
        if "client" in parts:
            for renderer in ("opengl", "vulkan"):
                if not os.path.exists(os.path.join(build, "gpl-defrag_%s_x86_64.so" % renderer)):
                    continue
                cenv = dict(env)
                if renderer == "vulkan":
                    icd = LAVAPIPE if os.path.exists(LAVAPIPE) else LAVAPIPE + ".disabled"
                    if not os.path.exists(icd):
                        print("skip   client vulkan: no lavapipe")
                        continue
                    cenv["VK_ICD_FILENAMES"] = cenv["VK_DRIVER_FILES"] = icd
                home = os.path.join(work, "client-" + renderer)
                os.makedirs(os.path.join(home, GAME))
                with open(os.path.join(home, GAME, "memsweep.cfg"), "w") as f:
                    f.write(client_script(maps))
                cenv["HOME"] = home
                results.append(run("client " + renderer, [
                    os.path.join(ROOT, "scripts", "headless.sh"), client, "+set", "fs_homepath", home] + common + [
                    "+set", "cl_renderer", renderer, "+set", "s_initsound", "0", "+set", "com_introplayed", "1",
                    "+set", "r_mode", "-1", "+set", "r_customWidth", "1280", "+set", "r_customHeight", "720",
                    "+set", "r_fullscreen", "0", "+set", "in_nograb", "1", "+set", "net_port", "27991",
                    "+exec", "memsweep.cfg"], build, os.path.join(home, "reports"), cenv, 1800,
                    os.path.join(home, "console.log")))
                shots = glob.glob(os.path.join(home, "*", "screenshots", "memsweep-*.jpg"))
                print("       %d of %d screenshots written" % (len(shots), min(2, len(maps))))
    finally:
        if not a.keep:
            shutil.rmtree(work, ignore_errors=True)
    print("memsweep: %d of %d runs clean" % (sum(results), len(results)))
    sys.exit(0 if results and all(results) else 1)


if __name__ == "__main__":
    main()
