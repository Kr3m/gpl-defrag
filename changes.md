# gpl-defrag — what has been done, by prompt

Up to 2026-12-19. The prompts are in `claude-notes/`. This file is drawn from `claude-notes/01-status.md`
and the commit log; the area notes have the detail. `tools/docs/md2pdf.py changes.md` makes a PDF.

| Prompt | Subject | State |
|---|---|---|
| 00–01 | Init prompt, status | done |
| 01 | Setup: hygiene, rules, workflow, engine | done |
| 02 | SuperHUD from NOTQ3L | done |
| 03 | CGAZ | in progress |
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

## 02 — SuperHUD

- NOTQ3L's SuperHUD runs in gpl-defrag: your `hud/defrag.cfg` is the default HUD (`cg_shud 1`, `ch_file defrag`), with
  new `DefragTimer` and `DefragTimer_Best` elements for the run and best times, and the race countdown on top.
  `cg_shud 0` gives the classic HUD back.
- `reloadHUD`, `+shudkey1`..`8`, `+shudchat` and `cg_dynamicmem` work; changing `ch_file` or `cg_shudStyle` reloads the
  HUD, and a missing file falls back to `defrag.cfg`. The edit mode comes with the menus.
- It passed the sanitizer build (client and server) and clang's analyzer; one old overflow in the game's random numbers
  was fixed on the way.

## 03 — CGAZ

- proxymod's CGAZ is in gpl-defrag's own cgame: `mdd_cgaz` and its settings, with proxymod's names and defaults, so
  your `bundle_hud.cfg` works unchanged. The zones follow DeFRaG's VQ3 and CPM, land where proxymod puts them, and
  are hidden in the scoreboard, intermission and free spectating.
- It is tested headless (standing, running, in the air, VQ3 and CPM), fuzzed with hostile settings and server data,
  and run under the sanitizers. Until you clean-room it, a build with it is GPL-3.
- proxymod's snap HUD (`mdd_snap` and its settings) is in too, drawn after the zones as proxymod does.
- Still to come in this step: DeFRaG's own `df_hud_cgaz`, and a pixel check against proxymod on DeFRaG.

## 04 — Menus

- **NOTQ3L's menus brought in (2026-12-20):** the new menus (OSP2-BE's BE UI as NOTQ3L carries it, with its classic
  Quake 3 screens) replace the old Quake 3 menus, with NOTQ3L's fonts, button art and background. QPub and NOT3W names
  are gone; Quake Live's HUD editor is left out. They build for Linux and Windows and pass every audit; two new fuzz
  targets cover the SuperHUD editor's document and player names. Next: tailoring every screen for DeFRaG and CGAZ.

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
- **Menus and audits (2026-12-18):** at your word, the menus will carry every DeFRaG and CGAZ option, organised by
  what it does, and every feature passes NOTQ3L's security audits before it is committed.
- **Security audits ported (2026-12-19):** NOTQ3L's audit tooling now runs here: the memory sweep (server, OpenGL and
  Vulkan clients under the sanitizers), fuzzing of every reader of outside input including the SuperHUD loader, clang's
  static analyzer against a reviewed baseline, the CVE lookup with its VEX record, and the reproducible-build check
  (`claude-notes/security.md`). On the way they found and fixed: unbounded printf in all the game code (a long
  `ch_file` or a hostile server's info string could overflow the stack), five SuperHUD file-parser bugs, and an
  uninitialised read in the slide move that never changed movement. All audits pass.
- **tmp/ guard (2026-12-19):** at your word, read-only is the only guard on `tmp/`: commands that only read from it or
  its links (builds, tests, the game reading your DeFRaG data) no longer ask; anything that would change it still does.
- **NOTQ3L's 8 ms work reviewed (2026-12-20):** at your ask, NOTQ3L's packet and tick work was checked against the
  engine here: the 125 Hz lock, a snapshot every 8 ms, a packet every 8 ms at any frame rate and no frame rate cap are
  all in. The game code took NOTQ3L's timer fix: above 125 fps, health and armor over 100 ran down up to eight times
  too slowly. Decided with you and recorded for the parity suite: each 8 ms step will use the input from the end of the
  step, as DeFRaG does at 125 (the only reference), every movement mechanic and movement cvar gets a scenario, and
  DeFRaG configs load and copy over unchanged.
- **What DeFRaG doesn't need, cut (2026-12-20):** at your word, gpl-defrag drops what DeFRaG has no use for, keeping
  the menus and look, NOTQ3L's engine and renderer code, the plugin host and stats (race times to a website),
  QuakePub compatibility, Quake Live/Workshop mounting and the capsule hitboxes. Gone so far: the QVM loader,
  interpreter and compilers (about 14,000 lines that the native-only rule had already switched off), the neural bot harness with its ONNX headers, and unlagged (the server again runs missiles and the grapple as Quake 3 and DeFRaG do; `g_unlagged` and `g_predictPVS` are gone), and the old build folders and Visual Studio projects (`make -C engine` is the one build). The bots went too (botlib and the bot AI); DeFRaG's `bot_*` cvars stay so its configs still load. Your intro: `video/gpl-defrag_intro.webm` plays at startup in place of id's logo and intro once you add it (`com_skipIntro 1` skips it), and a WebM always wins over a RoQ of the same name.
- **Quake 3, Quake Live and QPub demos (2026-12-26):** at your word, gpl-defrag plays demos of other games, an exception
  to "if it's not in DeFRaG, it's not in here": Quake 3 and its mods (DeFRaG, OSP, CPMA), Quake Live `.dm_91`, and your
  QPub engine's. The demo menu lists them with map, length and scores. The demo's map must be installed; if it isn't, the
  game says which one. Checking it for hostile demos also fixed several crashes a hostile server could have caused
  (`claude-notes/security.md`).
