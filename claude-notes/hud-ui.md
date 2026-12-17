# HUD and menus (plan, step 3)

**Decisions 2026-12-17 (Kr3m):** no cgame code from OSP2-BE. The SuperHUD comes from NOTQ3L. From OSP2-BE only its UI
(the BE UI menus), tailored for DeFRaG and for CGAZ, and the menus have cvar parity with DeFRaG.

## SuperHUD, from NOTQ3L

- Source: NOTQ3L `1f9535d`, `code/gamecode/shared/cgame/cg_superhud*.c/h` (65 files). It is OSP2-BE's SuperHUD
  (be v1.11) kept close to upstream, with `cg_superhud_compat.c/.h` mapping what it needs onto NOTQ3L's cgame, plus an
  edit mode (`cg_superhud_edit.c`).
- gpl-defrag's earlier port straight from OSP2-BE was removed (`6df0e66`, history in `cd4dbb3`); it crashed the native
  cgame in `CG_SHUDParserInit`. `assets/hud/defrag.cfg` (the cyan race HUD) stays and is the default `cg_superhud`.
- Port: copy the 65 files to `code/cgame/` and write gpl-defrag's side of `cg_superhud_compat.c/.h` (text drawing,
  lagometer, client info, team and round state that DeFRaG does not have map to "not there"). Elements that make no
  sense in DeFRaG (round scoreboard, attack/defend, flag status, team counts) stay compiled but unused by the default
  config. A `DefragTimer` element (from `cd4dbb3`, rewritten on NOTQ3L's element API) shows the run timer and best time.
- `cg_superhud ""` draws DeFRaG's classic HUD (`df_hud*`); any other value replaces it, except crosshair, scoreboard,
  center prints and CGAZ.
- Check: headless screenshots of `defrag.cfg` on `st1`, with and without `cg_superhud`; the edit mode opens and saves.

## Menus: the BE UI, tailored for DeFRaG and CGAZ

- Source: OSP2-BE's BE UI (`tmp/OSP2-BE` `8c1b693`, `code/be_ui`), taken from NOTQ3L's adapted copy
  (`code/gamecode/shared/be_ui`, 61 files: `uikit/`, `screens/`, `shared/`), which already builds natively on this engine
  as part of the `ui` module over `q3_ui`. Only the UI: no OSP2-BE cgame code comes with it.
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
  flags, and the menus reach every user-facing one. Inventory and how it is checked: `defrag-cvars.md`.
- Check: headless screenshots of every screen; a test that walks the menu table and finds every DeFRaG cvar.
