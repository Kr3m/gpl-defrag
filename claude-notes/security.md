# Security audits

**Rule (Kr3m, 2026-12-18):** every feature passes NOTQ3L's security audits before it is committed. The tooling is
NOTQ3L's, copied into `tests/`, `packaging/` and `scripts/` (`tests/IMPORT.md`).

## The audits

All run from `engine/` (`make -C engine <target>`), or the script directly from the repository root.

| Audit | Command | Passes when |
|---|---|---|
| Printf test | `make -C engine test-printf` | `tests/printf/test_ed_printf.c` prints `ok` under ASan and UBSan |
| Memory sweep | `make -C engine SANITIZE=1 -j$(nproc) release`, then `make -C engine memsweep` (`tests/memory/run.py`, `--keep` keeps the logs in `engine/build/memsweep/`) | every run quits by itself with no sanitizer report and no process of its group left |
| Fuzzing | `make -C engine fuzz FUZZ_SECONDS=60` (`tests/fuzz/build.py --run N [target…]`) | no crash, leak, hang or sanitizer report; inputs in `engine/build/fuzz/<target>-crash-*` |
| Static analysis | `make -C engine analyze` (`tests/analyze/run.py`; `--explain <path>` for clang's path to a finding) | no finding past `tests/analyze/baseline.txt` |
| Components and CVEs | `python3 scripts/vuln-check.py` (asks the NVD; `--offline` uses the day's cache in `engine/build/vuln/`) | every CVE of `packaging/components.json` has a `packaging/vex.json` entry that is neither exploitable nor in triage |
| Reproducible build | `python3 tests/repro/run.py [--worktree] [--platform windows]` | two builds of the same tree in two folders are identical |

Not ported yet: the Windows memory sweep kit, the SBOM (`make-sbom.py`, which needs NOTQ3L's packaging), round-trip
tests of stored data (none of gpl-defrag's own formats exists yet; each new one brings its round trip).

- The memory sweep reads the player's data where it is: `GPLDEFRAG_Q3PATH` (a folder holding `baseq3/pak0.pk3`) and
  `GPLDEFRAG_MAPSPATH` (DeFRaG's maps; it uses `st1`, `coldrun`, `palmslane`, `kool_rif01` when present).
- Each reader of outside input has a fuzz target: the engine's (pk3, BSP, network messages, PNG, JPEG, Ogg, WebM,
  RoQ, TrueType, VDF, the text parser), the cgame's SuperHUD file loader (`shudcfg`, the whole native cgame
  linked, `CG_Error` counted as a finding) CGAZ with hostile cvars and player states (`cgaz`), the menus' SuperHUD editor document (`shud`) player names through `Q_CleanName` / `Q_TextCode` (`names`), a whole demo of any game through the native cgame (`demo`) and the demo menu's scan (`demoscan`); `msg` reads both the Quake 3 and the Quake Live layout. A new reader brings its target.
- The analyzer baseline keeps findings that stay, each engine one with the reason it cannot happen; game code
  findings inherited from id's, OSP2-BE's and NOTQ3L's code ride on the sanitizer runs. A finding of new code is fixed,
  never added (`--update` rewrites the baseline and keeps the comments).

## Rules the audits found (must stay true)

- The game code's printf is bounded: `ED_vsnprintf( buf, size, … )` in `code/game/bg_misc.c` writes at most
  `size - 1` characters and returns the full length; `Com_sprintf` cuts to fit with a warning and returns what it
  wrote. There is no unbounded sprintf in the game code (`ED_vsprintf` and `BG_sprintf` are gone): don't reintroduce
  one. Its output is the same as the old one's (checked case by case, 2026-12-19).
- The SuperHUD file parser reads past the last line as an empty line (`CG_SHUD_CONFIG_INFO_CURRENT`,
  `cg_superhud_configparser.c`), passes over a character that is no visflag, and clamps every number to
  ±10,000,000 (`CG_SHUDClampFloat`). These are `GPL-DEFRAG` edits of NOTQ3L's copy; NOTQ3L has the same bugs.
- `_atoi` in `bg_misc.c` (the game code's sscanf) wraps long numbers without an int overflow.

## Findings

- 2026-12-18, SuperHUD: UBSan found `rand()`'s signed overflow in `bg_lib.c` (inherited); fixed as NOTQ3L did.
- 2026-12-19, tooling: the memory sweep found a stack overflow from a 300-character `ch_file`: `Com_sprintf` formatted
  without a bound, then failed. The cause was every printf of the game code (`ED_vsprintf`, `BG_sprintf`), which also
  let a hostile server's info string overflow the server-info menu (`ui_serverinfo.c`). The SuperHUD fuzz target
  found five parser bugs (a NULL line at the end of the file in three places, an endless loop on a stray character
  in `visflags`, infinite numbers reaching the elements). The analyzer found `endVelocity` read uninitialised in
  `PM_SlideMove` without gravity (`bg_phy.c`); the value was never used then, so it is zeroed with no change to
  movement.
- 2026-12-26, demo playback: reading the code found `CG_ShaderStateChanged` copying unbounded names from a
  configstring onto the stack, `clientNum & MAX_CLIENTS` indexing past the clients (`cg_ents.c`), and `tinfo`,
  `sv_maxclients` and use-item events trusted as indexes (a hostile server reached them too). The `demo` fuzz target
  found cgame stopping at events it has no case for, a colour from an unbounded weapon time, a client index taken from a
  speaker entity, and `AngleSubtract` never ending on angles past 2^32 (now `fmod` first; the same result for every
  smaller angle). The sanitizer client found `Q_rand`'s signed overflow (inherited; same values).
