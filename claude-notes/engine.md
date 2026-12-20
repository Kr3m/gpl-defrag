# Engine: NOTQ3L's, copied into `engine/`

gpl-defrag is a standalone game on the NOTQ3L engine (Quake3e based, native modules only). The engine is a
copy in `engine/`, never built or edited in `tmp/NOTQ3L`. Provenance: `engine/IMPORT.md` (NOTQ3L `1f9535d`, updated to `3f80546`; its *Updates from NOTQ3L* table lists each merge)
and `engine/IMPORT-NOTQ3L.md` (where NOTQ3L's engine came from: Quake3e `8209fb46` and the libraries).

## Where each rule lives

- `engine/code/qcommon/q_shared.h`, *GPL-DEFRAG: product names*: `PRODUCT_NAME` "GPL Defrag",
  `PRODUCT_SHORTNAME` / `BASEGAME` "gpl-defrag", home `~/.gpl-defrag`. No `DEFAULT_GAME`: one game, no modes,
  `fs_game` stays empty.
- `engine/Makefile`, `CNAME` / `DNAME`: `gpl-defrag.x64`, `gpl-defrag.ded.x64`, renderers
  `gpl-defrag_{opengl,vulkan}_x86_64.so`.
- `engine/gamecode.mk`: the native `qagame`, `cgame`, `ui` from `../code` (`game`, `cgame`, `beui`; the menus with their own headers and flags, `UI_FLAGS`), with the source
  lists of `code/srcs.mk`. Native only, no QVM build (decision 2026-12-18). `-std=gnu17`, as the engine. `-fno-fast-math
  -ffp-contract=off` (movement must give the same result on every build), `-Wl,--no-undefined` (a missing source is a
  link error, not a module that fails to load).
- `engine/Makefile`, *GPL-DEFRAG: gpl-defrag's own files*: `../assets` packed by `scripts/pack-pk3.py` into
  `gpl-defrag/zz-gpl-defrag.pk3`.
- `engine/code/qcommon/vm.c`, `VM_Create`: a native module from the install folder or an error. The QVM loader, the
  interpreter, the compilers (`vm_x86.c` and the others), the opcode tables and `vm_rtChecks` are deleted (Kr3m,
  2026-12-20); don't reintroduce them.
- Cut as DeFRaG has no use for them (Kr3m, 2026-12-20); don't reintroduce: the `NNBOT` harness and its ONNX headers;
  unlagged (`g_unlagged.c`, `g_unlagged`, `g_predictPVS`): the server runs missiles in the entity loop and starts the
  grapple at `level.time - MISSILE_PRESTEP_TIME`, as Quake 3 does, and sets `EF_CONNECTION` after 1 s without a command.
- No bots (Kr3m, 2026-12-20): `engine/code/botlib` and the game's `ai_*`/`g_bot.c` are deleted. The botlib syscalls
  (`BOTLIB_*`) are bad traps; `G_BOT_ALLOCATE_CLIENT` returns -1 and `ClientConnect` refuses a bot; the cgame/UI script
  precompiler (`trap_PC_*`) returns 0. `server/sv_bot.c` only registers DeFRaG's 30 `bot_*` cvars with its defaults and
  flags (`claude-notes/defrag-cvars.md`, *Cut features keep their cvars*).
- The intro (Kr3m, 2026-12-20): `qcommon/common.c`, `Com_Init`, plays `video/gpl-defrag_intro.webm` at startup when the
  file is there and `com_skipIntro` is 0; id's `idlogo.RoQ` and `intro.RoQ` never play by themselves. `cl_cin.c` plays
  `name.webm` before `name.roq` for any name, so a map's RoQ plays only when no WebM of the same name exists. Kr3m
  supplies the video (1080p).
- Engine changes after the import are marked `GPL-DEFRAG` in the code.

## Build and run

- `make -C engine -j$(nproc)`: everything into `engine/build/release-linux-x86_64/` (`gpl-defrag/` holds the
  modules and the pk3). `BUILD_GAMECODE=0` skips the modules; `make -C engine SANITIZE=1` is the ASan/UBSan build.
- The player's data is mounted read-only: `+set fs_q3path <folder that holds baseq3>` (pak0 needed), and DeFRaG maps
  with `+set fs_mapspath ~/.q3a/defrag` (only its paks, never its configs). Use a scratch `+set fs_homepath` in tests.
- Headless client: `scripts/headless.sh ./gpl-defrag.x64 +set s_initsound 0 … +screenshotJPEG name +quit`, run with
  `setsid`, then kill its process group and check `pgrep -af "gpl-defrag|Xvfb"`. Never a bare `xvfb-run`: the
  desktop is Wayland and SDL would open a window on the user's screens.

## Must stay true

- Client and dedicated server load a DeFRaG map with the native modules (headless check, 2026-12-17: `st1`, race
  countdown on screen).
- The shared game code: no `va_arg( ap, char )` (gcc makes it a trap), no `long` for 32-bit bit tricks (`Q_rsqrt`):
  `long` is 64 bits on Linux x86_64 and 32 on Windows (fixed in `c00d9e1`).
- Every module calls the engine through the padding `syscall( ... )` macro of its `*_syscalls.c` (from NOTQ3L
  `b8bfcc8`): the engine reads 14 (game) or 10 (cgame, ui) arguments, and a shorter call reads the caller's stack on
  Windows x64. Don't reintroduce a bare syscall pointer call.
- The engine's locked tick (`sv_fps` 125, `pmove_fixed` 1, `pmove_msec` 8, from NOTQ3L) stays: it is what makes the
  same inputs land in the same place at every frame rate.

## Left as imported (to clean up later)

- User-visible text still names NOTQ3L in places (`files.c` "NOTQ3L's own files…", `vk.c`, `cl_main.c`); NOTQ3L's
  mode logic (`not3w`, `notql`, `dayentech`, Quake Live data and Workshop, `fs_not3wpath`, `fs_osppath`) is inert for
  `gpl-defrag` but still compiled. `code/plugin/` (minqlx) is unbuilt.
- `stb_truetype.h`'s unused-function warnings come with NOTQ3L's `tr_font.c` (merged 2026-12-18); they are
  upstream's, not new warnings of gpl-defrag's code.
- NOTQ3L's test, packaging and minqlx targets are not imported. The Windows cross-build is
  `make -C engine PLATFORM=mingw64 USE_SDL=0` (builds, 2026-12-20; not run on Windows here).
- `make -C engine` is the only build: the old `build/linux` and `build/win32-msvc` projects and the MSVC projects in
  `engine/code/win32` are deleted (2026-12-20). The game code still has dead `Q3_VM` branches.
- No `default.cfg` of gpl-defrag's own yet: the one in the player's `pak0.pk3` is used.
- `build/linux-qvm` keeps only git-ignored leftovers (a link to Kr3m's workspace, old QVMs and `pak000.pk3`); they
  are Kr3m's to keep or remove.
