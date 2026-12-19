#!/usr/bin/env python3
# Checks tools/claude/guard-tmp.py: what it asks about and what it lets through.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
import json, subprocess, os
R = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
M = os.path.realpath(os.path.join(R, "tmp", "defrag"))
N = os.path.realpath(os.path.join(R, "tmp", "NOTQ3L"))
cases=[
 (f"GPLDEFRAG_MAPSPATH={M} python3 tests/memory/run.py", False),
 (f"./engine/build/release-linux-x86_64/gpl-defrag.x64 +set fs_mapspath {M}", False),
 (f"cat {N}/README.md", False),
 (f"cp {N}/code/x.c code/", False),
 (f"cp code/x.c {N}/code/", True),
 (f"rm {M}/st1.pk3", True),
 (f"echo hi > tmp/defrag/x", True),
 (f"make -C {N}", True),
 (f"make -C engine", False),
 (f"cd {N} && make", True),
 (f"cd {N} && git commit -m x", True),
 (f"GIT_OPTIONAL_LOCKS=0 git -C {N} log -1", False),
 (f"touch tmp/NOTQ3L/a", True),
 (f"sed -i s/a/b/ {N}/README.md", True),
 ("rm -rf .", True),
 (f"python3 tests/cgaz/run.py", False),
 (f"for f in tmp/*; do rm $f; done", True),
 (f"tar -xf a.tar -C {N}", True),
]
bad=0
for cmd, ask in cases:
    r=subprocess.run(["python3",R+"/tools/claude/guard-tmp.py"],input=json.dumps({"tool_name":"Bash","tool_input":{"command":cmd},"cwd":R}),capture_output=True,text=True,env=dict(os.environ,CLAUDE_PROJECT_DIR=R))
    got='"ask"' in r.stdout
    if got!=ask: bad+=1
    print("ok " if got==ask else "BAD", ask, cmd[:70])
print("guard-tmp: %d of %d cases wrong" % (bad, len(cases)))
raise SystemExit(1 if bad else 0)
