# Imported sources: the engine

The engine in `engine/` is copied from NOTQ3L, Kevin Remisoski's (Kr3m) stand-alone game built on
Quake3e. It is a copy: nothing in gpl-defrag links to, includes from or builds against NOTQ3L's folder.

| | |
|---|---|
| Source | NOTQ3L, `git@github.com:Kr3m/NOTQ3L.git`, branch `dev` |
| Commit | `1f9535d` ("Add the movement, frame-rate and knockback parity reports") |
| Imported | 2026-12-17, gpl-defrag commit "Import the NOTQ3L engine at 1f9535d", unmodified |
| Licence | GPL-2.0-or-later (`COPYING.txt`); vendored libraries keep their own |
| How | `git archive` of the commit (tracked files only), then the paths below |

Taken: `code/` (without `code/gamecode/`), `Makefile`, `COPYING.txt`, `id-readme.txt`, and NOTQ3L's own
`IMPORT.md` as `IMPORT-NOTQ3L.md`, which records where NOTQ3L's engine came from (Quake3e `8209fb46`,
dav1d, libopus, nestegg and the rest).

Left out: `code/gamecode/` (NOTQ3L's game modes: gpl-defrag builds its own game code from `../code`),
NOTQ3L's assets, blueprints, tests, tools, scripts, plugins folder at the top level, docs and its
project-management files. NOTQ3L's working tree had uncommitted changes when this was taken; they are
not in this copy.

Files are stored byte for byte, CRLF line endings included (`engine/.gitattributes`: `* -text`).

Changes made after the import are gpl-defrag's own and marked `GPL-DEFRAG` in the code; `git log` from the
import commit on shows them.

Demo playback (2026-12-26): `demo_protocols[]` plays 68 and 91 too, and Quake Live's data is no longer needed for a
`.dm_91`; `CL_GetValue` tells cgame that a demo plays (`demoPlaying_GPLDEFRAG`).

## Updates from NOTQ3L

| NOTQ3L commits | Merged | What |
|---|---|---|
| `1f9535d..3f80546` (25 commits) | 2026-12-18 | `git diff` of `code/` (without `code/gamecode/`) and `Makefile`, applied with the gpl-defrag changes kept: fixes from NOTQ3L's fuzz targets and clang's static analyzer (cm_load, cm_patch, files, msg, unzip, puff, botlib routing, tr_font, PNG and image loaders, server client handling), zlib's inflate for pk3s, libjpeg, libogg and vorbisfile brought up to date, renderer surface tables with their real function types, the Windows sanitizer build and reproducible builds. Left out: NOTQ3L's test, fuzz, memory-sweep and analyzer make targets (their `tests/` folders are not copied). The game-code fixes of the same range (module syscalls padded to the argument count the engine reads, `FOFS` through `__builtin_offsetof`) are ported to `code/` by hand. |
