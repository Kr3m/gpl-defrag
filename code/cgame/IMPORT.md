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
