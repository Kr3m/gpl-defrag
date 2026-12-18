# Status

Updated 2026-12-18. **Update this file in the last commit of every step.** It is the
hand-over between sessions: a new session reads `CLAUDE.md`, then this.

## Where things stand

- **Done (step 1, 2026-12-17):** the project skeleton; the NOTQ3L engine copied into `engine/` (`631b1c6`) and built
  as gpl-defrag (`b4fa1f8`) with the native modules; three native-only bugs in the game code fixed (`c00d9e1`); the
  OSP2-BE SuperHUD port removed (`6df0e66`). Client and dedicated server run DeFRaG's `st1` headless.
- **Planned:** SuperHUD and menus (`hud-ui.md`), CGAZ (`cgaz.md`), cvar parity (`defrag-cvars.md`), physics parity
  (`physics-parity.md`).
- **Decided 2026-12-18 (Kr3m):** native only, the QVM builds dropped (`dc5eb81`); the game code on gnu17 (`ac7fc96`);
  the parity reference is a test-only oDFe running DeFRaG at 125 fps (`physics-parity.md`).
- **Next:** step 2, the SuperHUD from NOTQ3L (imported unmodified in `9568c53`, being ported); then CGAZ, the menus and
  the parity suite.

## Steps

| Step | Prompt | State |
|---|---|---|
| 1 | setup (hygiene, rules, workflow, engine) | done |
| 2 | SuperHUD from NOTQ3L | in progress |
| 3 | CGAZ from proxymod | not started |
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
