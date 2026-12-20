# HUD and menus (plan, step 3)

**Decisions 2026-12-17 (Kr3m):** no cgame code from OSP2-BE. The SuperHUD comes from NOTQ3L. From OSP2-BE only its UI
(the BE UI menus), tailored for DeFRaG and for CGAZ, and the menus have cvar parity with DeFRaG.

## SuperHUD, from NOTQ3L

- Source: NOTQ3L's `code/gamecode/shared/cgame/cg_superhud*.c/h` (65 files, OSP2-BE's be v1.11 SuperHUD), unedited
  but for the `GPL-DEFRAG` lines listed in `code/cgame/IMPORT.md`. Checked against NOTQ3L `3f80546`: no newer change.
- gpl-defrag's side is `cg_shud_defrag.h/.c`, included by `cg_superhud_compat.h`: cvars (NOTQ3L's names and defaults,
  `ch_file` "defrag"), text through `CG_DrawString` (fonts: `numbers` is font 1, every other name bigchars;
  `DS_V*` alignment applied before drawing), NOTQ3L features DeFRaG lacks as "never" values (game modes, teams 4-7,
  missionpack weapons and means of death, spawn protection, armour type, killcam, demo player, stats window,
  announcer lines). The never-matching `case` values are why the header turns off `-Wswitch`.
- Memory: `cg_zone.c` (4 MB static zone, `Com_InitZoneMemory` first thing in `CG_Init`). `cg_dynamicmem` prints use.
- Wiring (one place each): `CG_RegisterCvars` / `CG_UpdateCvars` (changing `cg_shud`, `ch_file`, `cg_shudStyle`
  reloads the HUD), `CG_Init` (media, first load), `CG_Draw2D` (with `cg_shud` on: `CG_SHUDRoutine`, then the race
  countdown `CG_DrawWarmup` and the scoreboard cursor; the SuperHUD itself draws crosshair, centre print and
  scoreboard through `CG_SHUDDraw*` in `cg_draw.c`), `CG_Obituary` and the "You fragged" print (`cg_event.c`),
  `chat`/`tchat` (`cg_servercmds.c`), commands in `cg_consolecmds.c`.
- `DefragTimer` / `DefragTimer_Best`: `cg_superhud_element_defragtimer.c`, from `cg.timer_*` as the stock timers.
- Not available: the edit mode (`shudedit`), which needs NOTQ3L's UI-module part (`ui_shudedit`); it comes with the
  menus. `cg_shud 0` draws the classic HUD.
- Checks: headless screenshots of `defrag.cfg` on `st1`, with and without `cg_shud`; the sanitizer client through HUD
  reloads, a missing file, a bad style, toggles, `+shudkey1` and a map change (memory steady across reloads).
- Gotcha for scripted tests: `+set` on the command line runs at startup, before the map; change a cvar mid-run with
  `+<cvar> <value>`. The engine takes at most 32 `+` commands (`MAX_CONSOLE_LINES`); more are dropped silently.

## The HUD's look (decision 2026-12-20, Kr3m)

The HUD is gpl-defrag's own, not DeFRaG's 1:1: a polished, professional race-mod look that scales cleanly at any
resolution. DeFRaG's HUD cvars still exist and drive it (cvar parity), and menus, look and graphics are the one place
gpl-defrag may differ from DeFRaG.

## Menus: the BE UI, tailored for DeFRaG and CGAZ

- **Imported (2026-12-20):** `code/beui/`, NOTQ3L's whole q3-mode `ui` module at `4cc7cd34` (its `q3_ui`, OSP2-BE's
  BE UI in `be_ui`, its `qcommon` and the headers), folders as in NOTQ3L so its includes work (`code/beui/IMPORT.md`).
  It is built against its own `q_shared.h` and `bg_public.h`, never gpl-defrag's game headers: they are NOTQ3L's types
  (fonts, configstrings) and 330 errors stand between them. `code/beui/mode.h` sets NOTQ3L's mode switches. The classic
  `code/q3_ui` is gone; `code/ui/` (Team Arena's `ui_shared.h`) stays, the cgame and game include it. Only the UI: no
  OSP2-BE cgame code comes with it.
- Its art in `assets/`: NOTQ3L's fonts (`gfx/2d/*.cfg`, `nq*.png`), button art (`gfx/2d/hudres/rounded/`), the
  background (`gfx/be_ui/menuback.jpg`, shaders `gfx/be_ui/gd_menuback*` in `scripts/gpl-defrag_ui.shader`). No QPub or
  NOT3W name or art: a mounted game's `be_ui.shader` cannot replace gpl-defrag's backgrounds.
- Still NOTQ3L's until tailored: the main menu's player preview (NOTQ3L's `vesper` model, not in gpl-defrag: draws
  nothing), the title (no `gd_title` yet), the SOLO / PLAYER screens.
- DeFRaG-specific screens: main menu (Play a map, Demos and ghosts, Settings, Quit); a map browser that reads the
  player's DeFRaG map paks and shows best times; DeFRaG's demo browser (`df_demos_*`); ghosts (`df_ghost*`); settings
  pages for gameplay (`df_promode`, `df_mode`, tricks and fast caps), HUD (`df_hud*`, `df_drawSpeed`,
  `df_drawJumpmeters`, CHS `df_chs*`, accel meter `df_accel_*`), **CGAZ** (`mdd_cgaz*`, `mdd_snap*`, `df_hud_cgaz*`, with a
  live preview), timers and checkpoints, autorecord (`df_ar_*`), key maps (`df_keymaps*`), UI colours (`df_ui_*`),
  multiplayer and votes (`df_mp_*`, `df_vote_*`).
- Out: OSP2-BE and Quake Live specific screens (`beui_qlcvars.c`, team wheel, factories, vote data for other mods).
- `beui_cvar_desc.c` and `beui_settings_data.c` become DeFRaG's cvar table (`defrag-cvars.md`): one place for name,
  default, flags, range and the help line, shared by the menus and the in-game help.
- **Cvar parity:** every cvar DeFRaG 1.91.31 registers exists in gpl-defrag with the same name, default and archive
  flags, and the menus reach every user-facing one. The reference and its check: `defrag-cvars.md`.
- Check: headless screenshots of every screen; a test that walks the menu table and finds every DeFRaG cvar.
