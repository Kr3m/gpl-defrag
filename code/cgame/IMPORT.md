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
