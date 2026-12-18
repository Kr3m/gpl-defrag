# gpl-defrag — what has been done, by prompt

Up to 2026-12-18. The prompts are in `claude-notes/`. This file is drawn from `claude-notes/01-status.md`
and the commit log; the area notes have the detail. `tools/docs/md2pdf.py changes.md` makes a PDF.

| Prompt | Subject | State |
|---|---|---|
| 00–01 | Init prompt, status | done |
| 01 | Setup: hygiene, rules, workflow, engine | done |
| 02 | SuperHUD from NOTQ3L | in progress |
| 03 | CGAZ | not started |
| 04 | DeFRaG menus, cvar parity | not started |
| 05 | Physics parity suite | planned: a test-only oDFe running DeFRaG is the reference |

## 00–01 — Start-up

- `00-init-prompt.md` starts a new chat from nothing. `01-status.md` says where the work stands.
- `CLAUDE.md` holds the rules for every task, and `claude-notes/<area>.md` the detail of each area.

## 01 — Setup

- Your SuperHUD work was committed on `dev-branch`, then its OSP2-BE cgame code taken out again at your word (it stays
  in the history); your `assets/hud/defrag.cfg` stays.
- `tmp/` and everything its links lead to are read-only, enforced by a hook in `.claude/settings.json`.
- NOTQ3L's engine is copied into `engine/` and builds gpl-defrag as a standalone game: `gpl-defrag.x64`, the dedicated
  server, the OpenGL and Vulkan renderers and the native qagame, cgame and ui, in about 25 seconds.
- Three bugs that only native modules hit were fixed in the shared game code; one crashed the cgame on map load.
- Client and server run DeFRaG maps headless. Plans for the SuperHUD, CGAZ, the menus, cvar parity and the parity suite
  are in `claude-notes/`.

## Outside the numbered steps

- **Team:** Claude does the work; Hank coordinates through `taskmanager.md` and `response.md`.
- **Native only (2026-12-18):** at your word, gpl-defrag has no QVM support. The QVM builds and their tools are gone
  and the game code is built native only.
- **gnu17 (2026-12-18):** the game code moved from C99 to gnu17, the standard the engine already uses. The movement
  code compiles to the same machine code as before.
- **Parity reference (2026-12-18):** at your go, the parity suite compares against a test-only patched oDFe running
  DeFRaG at 125 fps. None of oDFe's code goes into gpl-defrag.
- **DeFRaG's cvars (2026-12-18):** at your suggestion, base DeFRaG's own cvarlist (821 cvars) is now the reference for
  the menus' parity, with a check that compares ours with it. 273 of the 533 DeFRaG's modules use are still missing
  here; the menus step closes that.
- **NOTQ3L's fixes (2026-12-18):** at your word, the 25 NOTQ3L commits since the engine was copied are merged in: the
  fixes its fuzzing and static analysis found in the file and network readers, updated zlib, libjpeg and libogg, and
  the Windows sanitizer and reproducible builds. The game code got the same two fixes (padded engine calls, entity
  field offsets).
