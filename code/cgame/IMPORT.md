# Imported sources: cgame

## SuperHUD (`cg_superhud*.c`, `cg_superhud*.h`, 65 files)

| | |
|---|---|
| Source | NOTQ3L, `git@github.com:Kr3m/NOTQ3L.git`, `code/gamecode/shared/cgame/cg_superhud*` |
| Commit | `1f9535d` (the files last changed in `64e0394`) |
| Imported | 2026-12-17, gpl-defrag commit "Import NOTQ3L's SuperHUD at 1f9535d", unmodified |
| Licence | GPL-2 (OSP2-BE's SuperHUD, be v1.11, by the OSP2 / OSP2-BE authors, as kept in NOTQ3L) |

NOTQ3L keeps the SuperHUD close to OSP2-BE's and maps what it needs onto its own cgame in
`cg_superhud_compat.c/.h`. gpl-defrag does the same onto its cgame: changes after the import are marked
`GPL-DEFRAG`, and `git log` from the import commit on shows them. No other OSP2-BE cgame code is taken (Kr3m,
2026-12-17).

Changes made for gpl-defrag (`GPL-DEFRAG` in the code): one include of `cg_shud_defrag.h` in
`cg_superhud_compat.h`; the fallback HUD name in `CG_SHUDLoadConfig` (`cg_superhud.c`); the `DefragTimer` and
`DefragTimer_Best` rows in the element table (`cg_superhud_private.c/.h`). gpl-defrag's side lives in its own files:
`cg_shud_defrag.c/.h` (cvars, text on gpl-defrag's fonts, the parts of NOTQ3L's cgame DeFRaG lacks as "not there") and
`cg_superhud_element_defragtimer.c`.

## Zone memory (`cg_zone.c`)

| | |
|---|---|
| Source | NOTQ3L, `code/gamecode/shared/qcommon/common.c`, its zone part (lines 1-580) |
| Commit | `96aed22` (the file's last change; NOTQ3L at `3f80546`) |
| Imported | 2026-12-18 |
| Licence | GPL-2.0-or-later (Quake3e's zone allocator, id Software) |

Include paths changed for gpl-defrag's folders, and two `GPL-DEFRAG` lines mark the unused names of the commented-out
debug print. Its header, `code/qcommon/qcommon.h`, is gpl-defrag's own with the same declarations.

## CGAZ (`cg_cgaz.c`, `cg_cgaz.h`)

| | |
|---|---|
| Source | cgame_proxymod, Kr3m's fork of Jelvan1's proxymod, `src/cg_cgaz.c` and `src/cg_snap.c` (the snap HUD), with the parts of `src/bg_pmove.c` (`PM_CmdScale`, `PM_AltCmdScale`, `PM_CheckJump`, `PM_GroundTrace`, `PM_CorrectAllSolid`, `PM_SetWaterLevel`, `PM_CheckDuck`), `src/cg_draw.c` (`CG_FillAngleYaw` and its projection), `src/cg_cvar.c` (`cvar_getInteger`, `ParseVec`) and `include/bg_local.h` (DeFRaG's movement constants) it needs |
| Commit | `cfa74ea` |
| Imported | 2026-12-19 |
| Licence | GPL-3.0-or-later: a build that contains it is GPL-3 until Kr3m clean-rooms it (decision 2026-12-17) |

Changes for gpl-defrag: one file, its helpers static and working on a copy of `cg.predictedPlayerState` (proxymod's
own state struct), never on the game's `pm`/`pml`; gpl-defrag's names and style; promode from `cgs.df_promode` instead
of DeFRaG's `PMF_PROMODE`; drawn in real pixels from `cgs.glconfig` with proxymod's scale (`y * vidWidth / 640`) and
the view's `cg.refdef.fov_x` unless `mdd_fov` is set; cvar strings parsed without `strtof`/`strtol`, every value kept
finite and in range, colours clamped to 0..1, and nothing drawn from a velocity or angle that is not a number; the
asserts and the `help` text left out. The snap HUD keeps only the per-zone acceleration it draws from (not
proxymod's x and y arrays), keeps its acceleration in 0..50 (a NaN or negative `mdd_snap_scale` draws nothing),
clamps `acosf`'s argument, and guards the colour and height scales against a zero range. A followed player or a demo draws with forward input: DeFRaG's
`stats[13]` input bits are not in gpl-defrag's player state.

## Demo translation (`cg_demo.c`, `../game/bg_demo.h`)

| | |
|---|---|
| Source | NOTQ3L, `code/gamecode/modes/notql/cgame/cg_qldemo.c`: the Quake Live tables (events, items, means of death, configstrings) |
| Commit | `c9e7041` |
| Imported | 2026-12-26 |
| Licence | GPL-2.0-or-later (Kr3m) |

The rest is gpl-defrag's own. The order of the fields in Quake Live's and CPMA's score commands is a fact of those
formats, read from the published descriptions in UberDemoTools and WolfcamQL; none of their code is used.
