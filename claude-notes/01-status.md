# Status

Updated 2026-12-26. **Update this file in the last commit of every step.** It is the
hand-over between sessions: a new session reads `CLAUDE.md`, then this.

## Where things stand

- **Done (step 1, 2026-12-17):** the project skeleton; the NOTQ3L engine copied into `engine/` (`631b1c6`) and built
  as gpl-defrag (`b4fa1f8`) with the native modules; three native-only bugs in the game code fixed (`c00d9e1`); the
  OSP2-BE SuperHUD port removed (`6df0e66`). Client and dedicated server run DeFRaG's `st1` headless.
- **Planned:** SuperHUD and menus (`hud-ui.md`), CGAZ (`cgaz.md`), cvar parity (`defrag-cvars.md`), physics parity
  (`physics-parity.md`).
- **Decided 2026-12-18 (Kr3m):** native only, the QVM builds dropped (`dc5eb81`); the game code on gnu17 (`ac7fc96`);
  the parity reference is a test-only oDFe running DeFRaG at 125 fps (`physics-parity.md`).
- **Done (step 2, 2026-12-18):** NOTQ3L's SuperHUD runs in gpl-defrag with `hud/defrag.cfg` as the default
  (`hud-ui.md`); NOTQ3L's fixes up to `3f80546` merged (`550c1af`).
- **Decided 2026-12-18 (Kr3m):** the menus carry every DeFRaG and CGAZ option, organised by what it does; every
  feature passes NOTQ3L's security audits (`security.md`).
- **Done (2026-12-19):** NOTQ3L's audit tooling ported and passing (`security.md`): memory sweep, fuzzing, analyzer,
  CVE lookup with VEX, reproducible build; the game code's printf bounded and the SuperHUD parser bugs it found fixed.
- **Step 3 in progress (2026-12-19):** proxymod's CGAZ (`mdd_cgaz*`) and snap HUD (`mdd_snap*`) draw in the native cgame
  (`cgaz.md`); left: DeFRaG's `df_hud_cgaz`, the pixel comparison with proxymod, a followed player's input.
- **NOTQ3L reviewed to `a0798324` (2026-12-19):** nothing to merge now. Its commits since `3f80546` are Quake Live
  mode work, branding, the BE UI editor (taken with the menus, step 4), docs, and a pmove change that runs each 8 ms
  step from the command as sent: not taken, because DeFRaG's own behaviour is the reference (the parity suite
  decides). Its clean-room tool (`tools/cleanroom/`, `a0798324`) is the way to clean-room CGAZ later.
- **Next:** the rest of step 3 (`df_hud_cgaz` needs a reference: DeFRaG's readme only describes it), the menus
  (step 4) and the parity suite.

- **Decided 2026-12-20 (Kr3m):** what DeFRaG lacks goes, except the menus, look and graphics, NOTQ3L's engine and
  renderer code, the plugin host and stats feed (race times to a website), QuakePub website compatibility, Quake
  Live/Steam/Workshop mounting (QL race maps) and the capsule hitboxes (off; gpl-defrag's game never uses them). Cut:
  the QVM loader, interpreter and compilers; the neural bot harness; unlagged; old build folders; the classic `q3_ui`.
  Open: bots, WebM playback (decision cards).
- **Decided 2026-12-20 (Kr3m):** the HUD is gpl-defrag's own: a polished race-mod look that scales at any resolution,
  not DeFRaG's 1:1; DeFRaG's cvars still drive it (`hud-ui.md`).
- **Queued 2026-12-20 (Kr3m):** VQL and PQL movement after the parity suite, as `df_promode 2` and `3` (0 and 1 stay
  DeFRaG's), the same physics cvars for all four (`physics-parity.md`); a clean-room CGAZ after the menus, drawing 1:1
  with proxymod's (`cgaz.md`).

- **Done 2026-12-26 (Kr3m's ask, an exception to the DeFRaG-only rule):** Quake 3, DeFRaG, OSP, CPMA, Quake Live
  (`.dm_91`) and QPub demos play, in the game and the demo menu (`demos.md`). To check with real data: a demo recorded by
  DeFRaG, and Quake 3 and Quake Live demos in their own maps.

## Steps

| Step | Prompt | State |
|---|---|---|
| 1 | setup (hygiene, rules, workflow, engine) | done |
| 2 | SuperHUD from NOTQ3L | done |
| 3 | CGAZ from proxymod | in progress: `mdd_cgaz`, `mdd_snap` done |
| 4 | DeFRaG menus, cvar parity | not started |
| 5 | physics parity suite | planned: a test-only oDFe is the reference |

## Open decisions (for the user)

None.

## Decisions to review

| Step | Decision | Instead of | Revert |
|---|---|---|---|
| 1 | The engine lives in `engine/` with its own Makefile; the game code stays in `code/` | the engine at the root, as in NOTQ3L | move the tree, `engine/gamecode.mk` paths |
| 1 | `fs_game` stays empty: `gpl-defrag` is the base game, no modes | a `DEFAULT_GAME` mode | `q_shared.h`, *GPL-DEFRAG* lines |
| 1 | gpl-defrag's assets packed as `gpl-defrag/zz-gpl-defrag.pk3` by `scripts/pack-pk3.py` | `pak000.pk3` with 7z, as the old QVM build did | `engine/Makefile` |
| 1 | The OSP2-BE SuperHUD port removed before NOTQ3L's comes in | fixing the port | revert `6df0e66` |
| 2 | Native only: the QVM build files, their tools and the `.asm` syscall stubs deleted; the source lists moved to `code/srcs.mk` | keeping a QVM developer build | revert `dc5eb81` |
| 2 | The SuperHUD's edit mode (`shudedit`) left out until the menus bring NOTQ3L's UI part | porting the UI part now | `cg_consolecmds.c` |
| 2 | Features DeFRaG lacks (freeze tag, clan arena, killcam, stats window…) are compiled "never" values, not removed elements | deleting those elements from the imported files | `cg_shud_defrag.h` |
| 3 | CGAZ's zones come from proxymod's own DeFRaG model (constants, 8 ms step), not from `bg_phy.c` | calling the game's pmove | `cg_cgaz.c` helpers |
| 2 | The game code builds as gnu17, the engine's standard | C23: it changes the meaning of old declarations, so more edits, and the mingw here is GCC 13 | `-std` in `engine/gamecode.mk` |

## Verification log

- 2026-12-17: project created from the AIProjectManager template.
- 2026-12-17: `make -C engine` builds everything; QVMs build; dedicated server loads `st1` with the native qagame; the
  client under `scripts/headless.sh` loads ui, qagame and cgame and draws `st1`'s race countdown; no test process left.
- 2026-12-18: native only and gnu17: `make -C engine` builds everything with no new warnings; `bg_pmove`,
  `bg_slidemove`, `bg_phy`, `bg_misc`, `bg_lib`, `q_math`, `q_shared`, `g_active` and `g_main` compile to the same
  machine code as with gnu99; the dedicated server loads `st1` with the native qagame; no process left.
- 2026-12-18: DeFRaG's own cvarlist (821 cvars) dumped headless from the test-only oDFe into
  `tests/cvars/defrag-1.91.31.tsv`; `tests/cvars/check.sh` on gpl-defrag: 260 of DeFRaG's 533 module cvars present,
  273 missing, 14 other defaults, 23 other flags (the menus step closes this); no test process left.
- 2026-12-18: SuperHUD: `make -C engine` builds with no new warnings; headless `st1` with `cg_shud 1` draws
  `defrag.cfg` (speed, health/armour bars, ammo, FPS, DefragTimer, race countdown) and with `cg_shud 0` the classic HUD;
  the `SANITIZE=1` client runs clean under ASan, UBSan and LeakSanitizer through HUD reloads, a missing file, a bad
  style, toggles, `+shudkey1` and a map change (zone use steady at 130,760 bytes), the server clean too; clang's
  analyzer finds nothing new; no test process left.
- 2026-12-19: audits: `make -C engine` builds with no warnings; `memsweep` 3 of 3 runs clean (server, OpenGL, Vulkan
  client, 2 of 2 screenshots each); `analyze` 232 findings, all in the baseline, 0 new; `vuln-check.py` 27 CVEs reach
  the versions in use, 0 open; `fuzz` every target clean; `repro/run.py --worktree` 8 files, 0 differ; no test
  process left.
- 2026-12-19: CGAZ: `make -C engine` builds with no new warnings; `tests/cgaz/run.py` draws the zones on st1 in VQ3
  and CPM standing, running and in the air, none with `mdd_cgaz 0`, survives hostile values; the memory sweep's client
  runs (with CGAZ and hostile values) clean under the sanitizers; fuzz target `cgaz` clean for 60 s; analyzer 0 new;
  no test process left.
- 2026-12-19: snap HUD: `make -C engine` builds with no new warnings; `tests/cgaz/run.py` draws both bars in VQ3 and
  CPM, none when off; fuzz target `cgaz` clean for 120 s; memory sweep 3 of 3 clean with both HUDs and hostile values;
  analyzer 0 new; no test process left.
- 2026-12-26: demo playback, in a cloud clone with OpenArena's data and `oa_dm1` in place of the maps: 15 Quake 3, OSP,
  CPMA and Quake Live sample demos and a `.dm_125` recorded with NOTQ3L play to their end; the sanitizer client plays
  6 of them clean; 5 damaged demos stop with an error message; the menu's reader gives map, length and scores of the
  samples. Fuzz targets `demo`, `demoscan` and `msg` clean, printf test ok, memory sweep 3 of 3
  clean, `repro/run.py --worktree` 8 files, 0 differ. The analyzer's clang 18.1.3 there differs from the baseline's: 19
  "new" findings, none in changed code (those in `common.c`, `sv_main.c` and `g_svcmds.c` checked: the untouched tree
  gives the same). Not run: `vuln-check.py` (the NVD was not reachable; no component changed), the
  Windows build, real Quake 3 and Quake Live data.
