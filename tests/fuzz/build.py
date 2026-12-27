#!/usr/bin/env python3
# gpl-defrag fuzz targets, from NOTQ3L's tests/fuzz/build.py. Copyright (C) 2026 Kevin Remisoski (Kr3m).
# GPL-2.0-or-later.
"""Build and run the libFuzzer targets of tests/fuzz/ with clang, AddressSanitizer and UBSan.

    tests/fuzz/build.py [--run SECONDS] [target ...]

Targets are built in engine/build/fuzz/. With --run each runs for SECONDS from its seed corpus (engine/build/fuzz/seeds/<target>, from make-seeds.py,
plus what earlier runs found in engine/build/fuzz/corpus/<target>); a crash, leak, hang or sanitizer report fails the run
and leaves the input in engine/build/fuzz/<target>-crash-*.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "engine", "build", "fuzz")
CC = os.environ.get("FUZZ_CC") or shutil.which("clang") or "clang"
SAN = ["-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", "-fno-omit-frame-pointer"]
# GCC, which builds both platforms, defines a left shift of a negative number; the vendored decoders' IDCTs rely on it
LIB = ["-fno-sanitize=shift-base"]
BASE = ["-std=gnu11", "-g", "-O1", "-w"] + SAN

C = "engine/code"
G = "code"
QSH = [C + "/qcommon/q_shared.c", C + "/qcommon/q_math.c"]
STUBS = ["tests/fuzz/stubs.c"]
ZLIB = [C + "/zlib/%s.c" % n for n in ("adler32", "crc32", "inffast", "inflate", "inftrees", "zutil")]


def makefile_objects(prefix):
    """sources of the Makefile's $(B)/client/<prefix>/... objects (dav1d, opus, ...), C only"""
    text = open(os.path.join(ROOT, "engine", "Makefile")).read()
    objs = sorted(set(re.findall(r"\$\(B\)/client/%s/([\w/]+)\.o" % prefix, text)))
    return [o for o in objs if not o.startswith(("x86/", "win32/"))]


def dav1d():
    src = []
    for o in makefile_objects("dav1d"):
        p = C + "/libdav1d/src/%s.c" % o
        if os.path.exists(os.path.join(ROOT, p)):
            src.append((p, ["-D_GNU_SOURCE", "-I" + C + "/libdav1d", "-I" + C + "/libdav1d/include"] + (["-DBITDEPTH=8"] if o.endswith("_tmpl") else [])))
    return src


def opus():
    flags = ["-DOPUS_BUILD", "-DUSE_ALLOCA", "-DHAVE_LRINTF", "-DHAVE_LRINT", "-DENABLE_HARDENING", "-fno-fast-math"] + \
        ["-I" + C + "/libopus/" + d for d in ("include", "celt", "silk", "silk/float", "")]
    return [(C + "/libopus/%s.c" % o, flags) for o in makefile_objects("opus") if os.path.exists(os.path.join(ROOT, C, "libopus", o + ".c"))]


def cgame():
    """the native cgame's sources, from code/srcs.mk (bg_* and q_* come from code/game)"""
    text = open(os.path.join(ROOT, G, "srcs.mk")).read()
    names = re.search(r"^CG_SRC = \\\n((?:.*\\\n)+)", text, re.M).group(1).replace("\\", " ").split()
    return [G + "/%s/%s.c" % ("game" if n.startswith(("bg_", "q_")) else "cgame", n) for n in names]


def plain(paths, flags=()):
    return [(p, list(flags)) for p in paths]


OGG = ["-I" + C + "/libogg/include", "-I" + C + "/libvorbis/include", "-I" + C + "/libvorbis/lib"]
VORBIS = [C + "/libvorbis/lib/%s.c" % n for n in (
    "bitrate", "block", "codebook", "envelope", "floor0", "floor1", "info", "lookup", "lpc", "lsp", "mapping0",
    "mdct", "psy", "registry", "res0", "sharedbook", "smallft", "synthesis", "vorbisfile", "window")] + \
    [C + "/libogg/src/bitwise.c", C + "/libogg/src/framing.c"]
JPEG = sorted(os.path.join(C, "libjpeg", f) for f in os.listdir(os.path.join(ROOT, C, "libjpeg")) if f.endswith(".c"))
CM = sorted(os.path.join(C, "qcommon", f) for f in os.listdir(os.path.join(ROOT, C, "qcommon")) if f.startswith("cm_") and f.endswith(".c"))

TARGETS = {
    "pk3": lambda: plain(["tests/fuzz/fuzz_pk3.c", C + "/qcommon/unzip.c"] + STUBS + QSH + ZLIB, ["-DZ_PREFIX", "-I" + C + "/qcommon"]),
    "png": lambda: plain(["tests/fuzz/fuzz_png.c", C + "/renderercommon/tr_image_png.c", C + "/qcommon/puff.c"] + STUBS + QSH),
    "jpeg": lambda: plain(["tests/fuzz/fuzz_jpeg.c", C + "/client/cl_jpeg.c"] + STUBS + QSH, ["-I" + C + "/libjpeg"]) + plain(JPEG, ["-I" + C + "/libjpeg"]),
    "msg": lambda: plain(["tests/fuzz/fuzz_msg.c", C + "/qcommon/msg.c", C + "/qcommon/huffman_static.c"] + STUBS + QSH),
    "ogg": lambda: plain(["tests/fuzz/fuzz_ogg.c"] + VORBIS, OGG),
    "webm": lambda: plain(["tests/fuzz/fuzz_webm.c", C + "/libnestegg/src/nestegg.c"],
                          ["-I" + C + "/libnestegg/include", "-I" + C + "/libdav1d/include", "-I" + C + "/libopus/include"]) + dav1d() + opus(),
    "roq": lambda: plain(["tests/fuzz/fuzz_roq.c", C + "/client/cl_roq.c"]),
    "ttf": lambda: plain(["tests/fuzz/fuzz_ttf.c"], LIB) + plain(STUBS + QSH),
    "vdf": lambda: plain(["tests/fuzz/fuzz_vdf.c", C + "/qcommon/fs_install.c"] + STUBS + QSH, ["-DFS_INSTALL_TEST"]),
    "parse": lambda: plain(["tests/fuzz/fuzz_parse.c"] + STUBS + QSH),
    "shudcfg": lambda: plain(["tests/fuzz/fuzz_shudcfg.c"] + cgame(), ["-DCGAME", "-Wno-error"]),
    "shud": lambda: plain(["tests/fuzz/fuzz_shud.c", "code/beui/be_ui/screens/beui_shud_doc.c",
                           "code/beui/be_ui/screens/beui_shud_meta.c"] + STUBS + QSH),
    "names": lambda: plain(["tests/fuzz/fuzz_names.c", "code/beui/qcommon/q_shared.c", "code/beui/qcommon/q_math.c"],
                           ["-Icode/beui/qcommon"]),
    "cgaz": lambda: plain(["tests/fuzz/fuzz_cgaz.c"] + cgame(), ["-DCGAME", "-Wno-error"]),
    "demo": lambda: plain(["tests/fuzz/fuzz_demo.c"] + cgame(), ["-DCGAME", "-Wno-error"]),
    "demoscan": lambda: plain(["tests/fuzz/fuzz_demoscan.c", "code/beui/be_ui/shared/be_demoscan.c", "code/beui/be_ui/shared/be_msg.c",
                               "code/beui/qcommon/q_shared.c", "code/beui/qcommon/q_math.c"], ["-Icode/beui/qcommon"]),
    "bsp": lambda: plain(["tests/fuzz/fuzz_bsp.c", "tests/fuzz/stubs_cm.c"] + CM + STUBS + QSH, ["-DBSPC_NOTQ3L_FUZZ"]),
}


# a whole font: the table directory points across the file
MAX_LEN = {"ttf": 1 << 20}


def build(name):
    objdir = os.path.join(OUT, "obj", name)
    os.makedirs(objdir, exist_ok=True)
    objs = []
    for src, flags in TARGETS[name]():
        obj = os.path.join(objdir, src.replace("/", "_")[:-2] + ".o")
        full = os.path.join(ROOT, src)
        # the headers beside the source count too: a changed struct size must not meet an old object
        here = os.path.dirname(full)
        newest = max([os.path.getmtime(full)] + [os.path.getmtime(os.path.join(here, h)) for h in os.listdir(here) if h.endswith(".h")])
        if not os.path.exists(obj) or os.path.getmtime(obj) < newest:
            lib = LIB if src.startswith(C + "/lib") else []
            subprocess.run([CC] + BASE + ["-fsanitize=fuzzer-no-link"] + lib + flags + ["-c", "-o", obj, full], cwd=ROOT, check=True)
        objs.append(obj)
    exe = os.path.join(OUT, "fuzz_" + name)
    subprocess.run([CC] + SAN + ["-fsanitize=fuzzer", "-o", exe] + objs + ["-lm", "-lpthread"], cwd=ROOT, check=True)
    return exe


def run(name, exe, seconds):
    corpus = os.path.join(OUT, "corpus", name)
    os.makedirs(corpus, exist_ok=True)
    seeds = os.path.join(OUT, "seeds", name)
    dirs = [corpus] + ([seeds] if os.path.isdir(seeds) else [])
    log = os.path.join(OUT, name + ".log")
    with open(log, "w") as f:
        r = subprocess.run([exe, "-max_total_time=%d" % seconds, "-timeout=10", "-rss_limit_mb=2560", "-max_len=%d" % MAX_LEN.get(name, 262144),
                            "-print_final_stats=1", "-artifact_prefix=" + os.path.join(OUT, name + "-")] + dirs,
                           stdout=f, stderr=subprocess.STDOUT, check=False)
    text = open(log, errors="replace").read()
    runs = re.findall(r"stat::number_of_executed_units:\s*(\d+)", text)
    cov = re.findall(r"cov: (\d+)", text)
    print("%-6s %s  %s runs, %s edges" % (name, "ok" if r.returncode == 0 else "FAILED (see %s)" % os.path.relpath(log, ROOT),
                                           runs[-1] if runs else "?", cov[-1] if cov else "?"))
    return r.returncode == 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--run", type=int, default=0, metavar="SECONDS")
    ap.add_argument("targets", nargs="*")
    a = ap.parse_args()
    names = a.targets or list(TARGETS)
    ok = True
    for n in names:
        exe = build(n)
        if a.run:
            ok = run(n, exe, a.run) and ok
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
