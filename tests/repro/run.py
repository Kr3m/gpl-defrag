#!/usr/bin/env python3
# gpl-defrag reproducible-build check, from NOTQ3L's tests/repro/run.py. Copyright (C) 2026 Kevin Remisoski (Kr3m).
# GPL-2.0-or-later.
"""Build one commit twice, in two folders of different names, and compare every output byte for byte.

    tests/repro/run.py [--commit REV | --worktree] [--platform linux|windows] [--keep]

The trees come from `git archive` (or, with --worktree, the files git tracks or would track as they are now). Exit 0 when both builds are identical.
"""
import argparse
import filecmp
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
MAKE = {"linux": [], "windows": ["PLATFORM=mingw64", "ARCH=x86_64", "USE_SDL=0"]}
OUT = {"linux": "engine/build/release-linux-x86_64", "windows": "engine/build/release-mingw64-x86_64"}
SKIP = (".o", ".d", ".a", ".new")


def outputs(tree, platform):
    base = os.path.join(tree, OUT[platform])
    rows = {}
    for d, dirs, names in os.walk(base):
        dirs[:] = sorted(x for x in dirs if x != "obj")
        for n in names:
            if not n.endswith(SKIP):
                p = os.path.join(d, n)
                rows[os.path.relpath(p, base)] = p
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--commit", default="HEAD")
    ap.add_argument("--platform", choices=sorted(MAKE), default="linux")
    ap.add_argument("--worktree", action="store_true")
    ap.add_argument("--keep", action="store_true")
    a = ap.parse_args()
    when = subprocess.run(["git", "log", "-1", "--format=%ct", a.commit], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()
    top = tempfile.mkdtemp(prefix="gpl-defrag-repro-")
    trees = [os.path.join(top, "first"), os.path.join(top, "second-tree")]
    try:
        for t in trees:
            os.makedirs(t)
            if a.worktree:
                names = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "-z"], cwd=ROOT, capture_output=True, check=True).stdout
                names = b"\0".join(n for n in names.split(b"\0") if n and os.path.isfile(os.path.join(ROOT, n.decode())))
                archive = subprocess.run(["tar", "-c", "--null", "-T", "-"], cwd=ROOT, input=names, capture_output=True, check=True).stdout
            else:
                archive = subprocess.run(["git", "archive", a.commit], cwd=ROOT, capture_output=True, check=True).stdout
            subprocess.run(["tar", "-x", "-C", t], input=archive, check=True)
            env = dict(os.environ, SOURCE_DATE_EPOCH=when, LC_ALL="C", TZ="UTC")
            r = subprocess.run(["make", "-C", "engine", "-j%d" % (os.cpu_count() or 2), "release"] + MAKE[a.platform], cwd=t, env=env,
                               stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
            if r.returncode:
                sys.exit("repro: the build in %s failed:\n%s" % (t, r.stderr[-2000:]))
        one, two = (outputs(t, a.platform) for t in trees)
        bad = sorted(set(one) ^ set(two)) + sorted(k for k in set(one) & set(two) if not filecmp.cmp(one[k], two[k], shallow=False))
        for k in sorted(one):
            if k not in bad:
                print("same  %s  %s" % (hashlib.sha256(open(one[k], "rb").read()).hexdigest()[:16], k))
        for k in bad:
            print("DIFF  %s" % k)
        print("%s %s: %d files, %d differ" % (a.platform, "work tree" if a.worktree else a.commit, len(one), len(bad)))
        sys.exit(1 if bad or not one else 0)
    finally:
        if a.keep:
            print("trees kept in", top)
        else:
            shutil.rmtree(top, ignore_errors=True)


if __name__ == "__main__":
    main()
