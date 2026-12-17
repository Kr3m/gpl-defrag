# CGAZ HUD (plan, step 3)

**Today** the player's DeFRaG draws CGAZ with Jelvan1's cgame proxymod (`cgamex86_64.so` in `~/.q3a/defrag`), which
runs on top of DeFRaG 1.91.31's `cgame.qvm` (`zz-defrag_vm_191.pk3`). `bundle_hud.cfg` turns DeFRaG's own CGAZ off and
proxymod's on: `df_hud_cgaz 0`, `mdd_cgaz 1`, `mdd_cgaz_yh "182 7"`, `mdd_cgaz_rgbaNoAccel "0 0 0 0"`, and the snap HUD
set up but off (`mdd_snap 0`, `mdd_snap_yh "182 2"`, `mdd_snap_def_rgba "1 1 4 .4"`, `mdd_snap_alt_rgba "0 0 0 0"`).

gpl-defrag loads no proxy and no QVM, so the HUD must be in its own native cgame.

## What exists

- **NOTQ3L and OSP2-BE: no CGAZ code at all** (checked 2026-12-17).
- **DeFRaG's own CampingGaz HUD** (`df_hud_cgaz`, `df_hud_cgaz_opacity`, `df_hud_cgaz_ypos`; DeFRaG's
  `docs/readme-[CampingGaz-HUD].txt`): an acceleration bar above the crosshair, a strafe helper bar below it (no-accel,
  accel, turn zones), a world-axes bar, and a speedometer. Closed source: rebuilt from its documented behaviour only.
- **proxymod's CGAZ** (`src/cg_cgaz.c`, 644 lines, GPL-3.0-or-later), local clone `/home/kevin/GitHub/cgame_proxymod`,
  Kr3m's fork, commit `cfa74ea`. Cvars and defaults: `mdd_cgaz` "0b1", `mdd_cgaz_trueness` "0b110",
  `mdd_cgaz_min_speed` "1", `mdd_cgaz_yh` "180 8", `mdd_cgaz_rgbaNoAccel` ".25 .25 .25 .5",
  `mdd_cgaz_rgbaPartialAccel` "0 1 0 .5", `mdd_cgaz_rgbaFullAccel` "0 .25 .25 .5", `mdd_cgaz_rgbaTurnZone` "1 1 0 .5".
  It re-runs the current frame's pmove from the predicted state and the current usercmd, then draws the zones from the
  acceleration math (`update_d_min`, `update_d_opt`, `update_d_max`).
- gpl-defrag's `cgaz` branch: `code/cgame/cg_cgaz.c` (May 2024, "cgaz broken"), an earlier port with proxymod's address
  comments.

## Plan

**Decision 2026-12-17 (Kr3m):** proceed with proxymod's code now; Kr3m clean-rooms it later. Until then a build that
contains it is GPL-3 (allowed: id's and Quake3e's code are GPL-2-or-later), and `code/cgame/IMPORT.md` records it.

1. `code/cgame/cg_cgaz.c` from proxymod `cfa74ea`: its pmove re-run calls gpl-defrag's own `bg_pmove` code (VQ3 and
   CPM through `df_promode`), so the zones always match the physics the game runs, not a copy of it. proxymod's helpers
   (`cvar_getInteger`, its draw and `help` code) map onto gpl-defrag's `CG_FillRect`, `trap_Cvar_*` and cvar table.
2. Same cvar names, defaults and archive flags as proxymod, so `bundle_hud.cfg` works unchanged; `mdd_cgaz_*` listed in
   `docs/` and the in-game help.
3. Drawn in `CG_Draw2D` after the crosshair, scaled to the 640×480 virtual screen with the engine's wide-screen bias,
   hidden in the scoreboard, during intermission and when spectating free.
4. Then `mdd_snap` (snap zones; same source file family), and DeFRaG's own `df_hud_cgaz` for parity, rebuilt from its
   documented behaviour.
5. Menu: a CGAZ page in the DeFRaG settings (`hud-ui.md`) for every `mdd_cgaz*`, `mdd_snap*` and `df_hud_cgaz*` cvar.
6. Check: a headless screenshot per state (strafing left and right, ground, air, CPM air control) against proxymod on
   DeFRaG with the same demo; the zone edges agree to a pixel at 1280×720.
