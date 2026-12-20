# CGAZ and snap HUDs (step 3)

DeFRaG players draw CGAZ with Jelvan1's cgame proxymod on top of DeFRaG 1.91.31's `cgame.qvm`; `bundle_hud.cfg`
turns DeFRaG's own off and proxymod's on (`df_hud_cgaz 0`, `mdd_cgaz 1`, `mdd_cgaz_yh "182 7"`,
`mdd_cgaz_rgbaNoAccel "0 0 0 0"`, the snap HUD set up but off). gpl-defrag loads no proxy and no QVM, so the HUD is
in its own native cgame. NOTQ3L and OSP2-BE have no CGAZ code.

## mdd_cgaz (done, 2026-12-19)

- **Where:** `code/cgame/cg_cgaz.c` (`CG_DrawCGaz`, `CG_CGazRegisterCvars`), called from `CG_Draw2D` (`cg_draw.c`)
  under the rest of the HUD, and from `CG_RegisterCvars` (`cg_main.c`). Source and changes: `code/cgame/IMPORT.md`.
- **Licence (decision 2026-12-17, Kr3m):** proxymod's code, GPL-3.0-or-later; a build with it is GPL-3 until Kr3m
  clean-rooms it.
- **Model:** proxymod's, i.e. DeFRaG's constants and its 8 ms step, re-run on a copy of `cg.predictedPlayerState` and
  the current usercmd (`trap_GetUserCmd`). It never touches the game's `pm`/`pml`. **Decision 2026-12-19 (Claude):** the
  zones come from proxymod's own DeFRaG model, not from gpl-defrag's `bg_phy.c`, because the game's movement is not at
  parity yet (step 5); once it is, both agree. Revert: replace the helpers with calls into `bg_phy.c`.
- **Cvars:** proxymod's names, defaults and flags (`CVAR_ARCHIVE | CVAR_NODEFAULT`): `mdd_cgaz`, `mdd_cgaz_trueness`,
  `mdd_cgaz_min_speed`, `mdd_cgaz_yh`, `mdd_cgaz_rgba{NoAccel,PartialAccel,FullAccel,TurnZone}`, plus proxymod's
  `mdd_fov` and `mdd_projection`; binary `0b…` values parsed as proxymod does. Listed in `docs/client.txt`.
- **Drawing:** real pixels; x from the projection over `cg.refdef.fov_x` (or `mdd_fov`), y and h in proxymod's units
  (`* vidWidth / 640`), so a DeFRaG config lands where it did. Hidden with `cg_draw2D 0`, the scoreboard, intermission,
  the dead and free spectators; drawn when following.
- **Input it must survive:** every cvar value is kept finite and in range, colours in 0..1; nothing is drawn from a
  non-finite velocity or view angle (they come from the server). Fuzz target `cgaz` (`tests/fuzz/fuzz_cgaz.c`):
  every rectangle finite and on screen, every colour in range.
- **Check:** `tests/cgaz/run.py [--keep]`: headless st1, VQ3 and CPM, standing, running and in the air, zones counted
  by colour on the bar's row; off draws nothing; hostile values don't stop it. The memory sweep's client run draws it
  too, with hostile values, under the sanitizers.
- **Gotcha:** below 320 ups in the air every direction near the velocity accelerates, so there is no partial zone
  then; that is right, not a bug.

## mdd_snap (done, 2026-12-19)

- **Where:** the same file, `CG_SnapPmove` and `CG_SnapDraw`, drawn after the strafe zones (proxymod's order) from
  `CG_DrawCGaz`. proxymod's names and defaults (`mdd_snap` `0b00011`: on, as in proxymod; DeFRaG's `bundle_hud.cfg`
  sets it to 0), listed in `docs/client.txt`.
- **Model:** proxymod's: with no input, forward and right; the zones for one quadrant from the acceleration a frame
  adds (at most 50, `SNAP_MAX_ACCEL`), cached until it changes (`CG_SnapUpdateState`).
- **Check:** `tests/cgaz/run.py` counts the two alternating colours on the snap bar's row; fuzz target `cgaz` and the
  memory sweep cover it with hostile values.

## Left

- **Clean room (queued 2026-12-20, Kr3m, after the menus):** rewrite CGAZ and the snap HUD from the formulas with
  NOTQ3L's clean-room tool (`tools/cleanroom/`), so gpl-defrag goes back to GPL-2.0-or-later. It must draw 1:1 with
  the proxymod port (same cvars, same pixels: compare screenshots of both builds on the same demo). HUD only: it
  cannot change movement.
- **Comparison report (Kr3m, 2026-12-20):** `docs/cgaz-cleanroom.pdf`, kept up to date as the rewrite goes: one page per
  feature (each `mdd_cgaz` zone, each snap HUD mode, the cvars and colours), proxymod's and the clean-room drawing side
  by side from the same demo frame, a pixel-difference image and count, and the behaviour in words with the formulas.
  It never puts proxymod's code next to the new code: the writer of the clean-room code must not see proxymod's, and
  a document holding GPL-3 code would carry its licence.

- A followed player or a demo draws with forward input: DeFRaG sends the player's keys in `stats[13]`
  (`PSF_USERINPUT_*`), gpl-defrag's player state does not. Adding it is a boundary change (player state, demos).
- DeFRaG's own `df_hud_cgaz`, rebuilt from its documented behaviour
  (`docs/readme-[CampingGaz-HUD].txt`), for parity.
- A pixel comparison with proxymod on DeFRaG (the test-only oDFe) with the same demo, at 1280×720.
- Menu: a CGAZ page for every `mdd_cgaz*`, `mdd_snap*` and `df_hud_cgaz*` cvar (step 4).
