# Imported sources: tests

NOTQ3L's audit tooling (`claude-notes/security.md`), copied and adapted to gpl-defrag's layout (the engine in
`engine/`, the game code in `code/`). All of it is Kevin Remisoski's (Kr3m) own code in NOTQ3L, GPL-2.0-or-later.

| | |
|---|---|
| Source | NOTQ3L, `git@github.com:Kr3m/NOTQ3L.git` |
| Commit | `82d988c` |
| Imported | 2026-12-19 |
| Licence | GPL-2.0-or-later |

| gpl-defrag | From NOTQ3L | Changed |
|---|---|---|
| `analyze/run.py` | `tests/analyze/run.py` | runs `make -n` in `engine/`; paths reported from the repository root (`engine/code/…`, `code/…`) |
| `analyze/baseline.txt` | made here by `run.py --update` | the reasons for NOTQ3L's reviewed findings carried over where the file is the same; gpl-defrag's own traced |
| `memory/run.py` | `tests/memory/run.py` | DeFRaG maps instead of Quake Live's; the client run drives the SuperHUD; no bots, no Windows kit yet |
| `memory/lsan.supp` | `tests/memory/lsan.supp` | its comment |
| `fuzz/build.py` | `tests/fuzz/build.py` | engine sources under `engine/code`; no `cfgimport`, `shud`, `qlhud` (NOTQ3L's own readers); new `shudcfg` |
| `fuzz/make-seeds.py`, `fuzz/ttf_cves.py` | same names | output in `engine/build/fuzz`; seeds for `shudcfg` from `assets/hud` |
| `fuzz/fuzz_{bsp,jpeg,msg,ogg,parse,pk3,png,roq,ttf,vdf,webm}.c`, `fuzz/fuzz.h`, `fuzz/stb_raw.c`, `fuzz/stubs.c`, `fuzz/stubs_cm.c` | same names | include paths only (`engine/code`) |

gpl-defrag's own: `demos/run.py`, `fuzz/fuzz_demo.c`, `fuzz/fuzz_demoscan.c`, `fuzz/fuzz_shudcfg.c` (the cgame's SuperHUD loader, with the whole native cgame linked) and
`printf/test_ed_printf.c` (the game code's printf).
