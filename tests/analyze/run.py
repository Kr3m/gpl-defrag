#!/usr/bin/env python3
# gpl-defrag static analysis, from NOTQ3L's tests/analyze/run.py. Copyright (C) 2026 Kevin Remisoski (Kr3m).
# GPL-2.0-or-later.
"""Run clang's static analyzer over every C file the Linux release build compiles (engine/ and code/), with that build's flags.

    tests/analyze/run.py [-j N] [--update] [--list] [--explain] [path ...]

A finding is keyed by its file, checker and message, counted once per line however many modes compile the file.
tests/analyze/baseline.txt holds the findings that stay, each engine one with the reason it cannot happen. The run
fails on any finding past the baseline; a new finding is fixed, not added. --update rewrites the baseline from this
run and keeps the comments above each finding. --list prints every finding with its line. Paths limit the run to
the files under them; --explain prints clang's own report for those files, with the path that leads to each finding.
"""
import argparse
import collections
import os
import re
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ENGINE = os.path.join(ROOT, "engine")
BASELINE = os.path.join(ROOT, "tests", "analyze", "baseline.txt")
CLANG = os.environ.get("ANALYZE_CC") or "clang"
DROP = {"-c", "-MMD", "-MP", "-pipe", "-flto", "-ffunction-sections", "-fstack-clash-protection"}
HEADER = """# clang --analyze findings that stay, as tests/analyze/run.py counts them: "<count> <file>: <message> [<checker>]".
# Each core.* and unix.* finding of the engine was traced by hand; the comment above it says why it cannot happen.
# The rest are dead stores, findings in the bundled libraries (each decoder has a fuzz target) and in the game code
# that came from id's, OSP2-BE's and NOTQ3L's (run under the sanitizers). A finding of new code is fixed,
# never added here.
"""
WARN = re.compile(r"^((?:\.\./)?code/[^:]+):(\d+):\d+: warning: (.*) \[([\w.-]+)\]$")


def repo_path(p):
    """a path as make prints it (from engine/) to one from the repository root"""
    return p[3:] if p.startswith("../code/") else "engine/" + p


def commands():
    """(source, flags) of every compile command of the release build, from a dry run of all of it"""
    out = subprocess.run(["make", "-n", "-B", "V=1", "release"], cwd=ENGINE, stdout=subprocess.PIPE,
                         stderr=subprocess.DEVNULL, check=True).stdout.decode()
    seen, jobs = set(), []
    for line in out.splitlines():
        if " -c " not in line or not line.split(" ", 1)[0].endswith(("cc", "gcc", "clang")):
            continue
        args = shlex.split(line)
        src = next((a for a in args if a.endswith(".c") and a.startswith(("code/", "../code/"))), None)
        if not src:
            continue
        for i, a in enumerate(args[:-1]):
            if a == "-include" and not os.path.exists(os.path.join(ENGINE, args[i + 1])):
                sys.exit("analyze: %s is missing; build the release first (make -C engine release)" % args[i + 1])
        flags, skip = [], False
        for a in args[1:]:
            if skip:
                skip = False
            elif a in ("-o", "-MF", "-MT"):
                skip = True
            elif a not in DROP and a != src:
                flags.append(a)
        key = (src, tuple(flags))
        if key not in seen:
            seen.add(key)
            jobs.append((src, flags))
    return jobs


def analyze(job, explain=False):
    src, flags = job
    r = subprocess.run([CLANG, "--analyze", "-o", "/dev/null", "-Wno-unknown-warning-option", "-Wno-unused-command-line-argument"]
                       + (["-Xclang", "-analyzer-output=text"] if explain else []) + flags + [src],
                       cwd=ENGINE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False)
    if explain:
        print(r.stdout.decode(errors="replace"), end="")
    found = set()
    text = r.stdout.decode(errors="replace")
    if r.returncode != 0:
        return None, "%s: %s" % (repo_path(src), next((l for l in text.splitlines() if "error" in l), "clang exited with %d" % r.returncode))
    for line in text.splitlines():
        m = WARN.match(line[2:] if line.startswith("./") else line)
        if m and m.group(4).startswith(("core", "unix", "security", "deadcode", "nullability", "optin", "alpha", "cplusplus", "valist", "osx")):
            found.add((repo_path(m.group(1)), int(m.group(2)), m.group(4), m.group(3)))
    return found, None


def load_baseline():
    """the counted findings, and the comment lines above each (why it stays)"""
    base, notes, pending = collections.Counter(), {}, []
    if os.path.exists(BASELINE):
        for line in open(BASELINE, encoding="utf-8"):
            line = line.rstrip("\n")
            if line.startswith("#"):
                if line + "\n" not in HEADER:  # the header is written again by --update
                    pending.append(line)
            elif line:
                n, key = line.split(" ", 1)
                base[key] = int(n)
                notes[key], pending = pending, []
    return base, notes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-j", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--update", action="store_true")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--explain", action="store_true")
    ap.add_argument("paths", nargs="*")
    a = ap.parse_args()
    jobs = commands()
    if a.paths:
        if a.update:
            sys.exit("analyze: --update covers the whole build, not some files")
        jobs = [j for j in jobs if any(repo_path(j[0]).startswith(p.rstrip("/")) for p in a.paths)]
    if a.explain:
        for src, flags in {j[0]: j for j in jobs}.values():
            analyze((src, flags), True)
        return
    found, failed = set(), []
    with ThreadPoolExecutor(a.j) as pool:
        for f, err in pool.map(analyze, jobs):
            if err:
                failed.append(err)
            else:
                found |= f
    if failed:
        print("\n".join(failed))
        sys.exit("analyze: %d of %d compile commands could not be analysed" % (len(failed), len(jobs)))
    count = collections.Counter("%s: %s [%s]" % (path, msg, checker) for path, _, checker, msg in found)
    if a.list:
        for path, line, checker, msg in sorted(found):
            print("%s:%d: %s [%s]" % (path, line, msg, checker))
    if a.update:
        _, notes = load_baseline()
        with open(BASELINE, "w", encoding="utf-8") as f:
            f.write(HEADER)
            for key in sorted(count):
                f.write("".join(n + "\n" for n in notes.get(key, [])) + "%d %s\n" % (count[key], key))
        print("analyze: %d files, %d findings written to the baseline" % (len(jobs), sum(count.values())))
        return
    base, _ = load_baseline()
    if a.paths:
        base = collections.Counter({k: n for k, n in base.items() if any(k.startswith(p.rstrip("/")) for p in a.paths)})
    new = {k: n - base.get(k, 0) for k, n in count.items() if n > base.get(k, 0)}
    for k in sorted(new):
        print("NEW %d x %s" % (new[k], k))
        for path, line, checker, msg in sorted(found):
            if "%s: %s [%s]" % (path, msg, checker) == k:
                print("    %s:%d" % (path, line))
    gone = sum(n - count.get(k, 0) for k, n in base.items() if n > count.get(k, 0))
    print("analyze: %d compile commands, %d findings, %d in the baseline, %d new%s" % (
        len(jobs), sum(count.values()), sum(base.values()), sum(new.values()), ", %d fixed since the baseline" % gone if gone else ""))
    sys.exit(1 if new else 0)


if __name__ == "__main__":
    main()
