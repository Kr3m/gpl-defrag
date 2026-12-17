# gpl-defrag initialization prompt

Paste everything below the line into a fresh session started in `/home/kevin/GitHub/gpl-defrag`. The session needs no
memory of earlier chats: `CLAUDE.md`, `claude-notes/01-status.md` and the notes hold everything.

---

Mode: read-only
Plan: first
Commit: no

## What this is

gpl-defrag is a GPL remake of DeFRaG as a standalone game on the NOTQ3L engine (copied into `engine/`), with DeFRaG's
physics (VQ3 and CPM, the same at every frame rate), HUD, SuperHUD, CGAZ and menus, native modules only.

## Do this now

1. Read `CLAUDE.md` (the rules), then `claude-notes/01-status.md` (what is done, decided and open, and
   which step is next), then `claude-notes/README.md`.
2. Check the state matches the status file: `git status -sb`, `git log --oneline | head`, `ls`, and that
   the symlinks under `tmp/` resolve. Do not change anything.
3. Report in a few lines: where the project stands, the next step, the open decisions with the
   recommendations, and anything in the status file that no longer matches what you see.
4. Wait. When the user says go, open the next step's prompt and follow it. Each step's prompt ends by
   updating `01-status.md` and `changes.md`.

## The steps

| Step | Prompt | Closes when |
|---|---|---|
| 1 | setup: hygiene, rules, workflow, engine | done 2026-12-17: the engine builds, client and server run `st1` headless |
| 2 | SuperHUD from NOTQ3L (`hud-ui.md`) | `defrag.cfg` draws on `st1` in a headless screenshot |
| 3 | CGAZ from proxymod (`cgaz.md`) | zones match proxymod on DeFRaG for the same demo |
| 4 | DeFRaG menus from the BE UI, cvar parity (`hud-ui.md`, `defrag-cvars.md`) | every DeFRaG cvar exists and is reachable |
| 5 | physics parity suite (`physics-parity.md`), after Kr3m picks the harness | every scenario equal to DeFRaG at every fps |
