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
