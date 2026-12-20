# DeFRaG cvars: the parity reference

The menus and the game must have cvar parity with DeFRaG 1.91.31 (`hud-ui.md`): every cvar its modules use exists in
gpl-defrag with the same name, default and flags, and the menus reach every user-facing one.

## The reference

`tests/cvars/defrag-1.91.31.tsv`: DeFRaG's own `cvarlist`, 821 cvars, each with its flags, its default and the DeFRaG
QVMs that name it (or `engine`). Made 2026-12-18 by `tests/cvars/make-reference.sh`: base DeFRaG 1.91.31 (Quake 3's
pak0-8, the five `zz-defrag_*` pk3s and `st1.pk3`, linked, never copied; no player config, no add-on pk3, no proxymod)
in the test-only oDFe of `tests/odfe/build.sh`, headless and muted, on `st1`, so the ui, cgame and qagame have all
registered theirs.

- Defaults are the reset values (`cvar_modified`), not what the run set. Absolute paths are written `<path>`.
- A cvar belongs to a module when its name is a string in that module's QVM: 533 do (240 of them `df_`), 288 are the
  engine's.
- Proxymod's `mdd_*` cvars are not in it (base DeFRaG only); `cgaz.md` has their defaults.

## The check

`tests/cvars/check.sh <folder that holds baseq3> <DeFRaG folder>` dumps gpl-defrag's cvars the same way and writes
`tests/work/cvars-report.md`: missing cvars by family, other defaults, other flags, then the engine's for information.
It exits 1 while anything differs; the menus step (step 4) makes it pass.

Baseline 2026-12-18: of DeFRaG's 533, 260 exist here and 273 are missing (nearly all `df_*` and `defrag_*`, some `cg_`
and `g_`); 14 have another default and 23 other flags.

## DeFRaG configs (Kr3m, 2026-12-20)

Every cvar lines up with DeFRaG's (name, default, flags; the locked tick is the only exception), and a player's DeFRaG
config (`autoexec.cfg`, `q3config.cfg`, any `exec`'d file, with binds and `vstr` chains) loads in gpl-defrag as it is
and can be copied into gpl-defrag's home folder unchanged. The original file is never written: gpl-defrag reads it
only, and writes its own config in its own home folder. **To build with the menus:** a test that execs sample DeFRaG
configs (the reference install's and hand-made ones covering every `df_*` family) and checks that every cvar takes the
value the file sets, nothing is reported unknown, and the source file's bytes and mtime are unchanged afterwards.
NOTQ3L's config import (`code/qcommon/cfg_import.c`, a bounded reader for another game's configs) is the model if an
import step is wanted. The locked tick cvars (`pmove_*`, `sv_fps`, `com_maxfps` below 125) in a config are ignored
with one line each, not errors.

## Differences that matter beyond the menus

- `g_synchronousClients`: DeFRaG's default is 1, ours 0.
- `g_gravity`, `g_speed`, `g_knockback`: DeFRaG flags them `sC` (sent to clients, cheat-protected), ours have no flags;
  `g_quadfactor` and `g_weaponrespawn` are `C` in DeFRaG.
- `df_promode`: `SL` in DeFRaG (latched: it takes effect on the next map), `Ss` here.
- `pmove_fixed`, `pmove_msec`, `sv_fps`: read-only here, by design (the locked tick, `engine.md`).
- `cg_footsteps`: archived in DeFRaG, cheat-protected here.
- Engine defaults that differ (`protocol`, `rate`, `sv_pure`, `r_lodbias`, `r_subdivisions`, `cl_allowDownload`,
  `bot_enable`) come from NOTQ3L and are reviewed with the menus.

## Cut features keep their cvars

When code DeFRaG has no use for is removed, the cvars DeFRaG's cvarlist has for it stay registered with DeFRaG's
name, default and flags (doing nothing), so `tests/cvars/check.sh` and DeFRaG configs still line up. The bots are the
case in point: DeFRaG lists 30 `bot_*` cvars (`bot_enable` defaults to 0), and they stay if the bots go.

## What each cvar means

DeFRaG's `docs/` (`readme-[HUD]`, `readme-[MenuSystem]`, `readme-[Meters]`, `readme-[DF-Configs]` and the rest) and its
per-cvar help texts in `system/help/` (199 files) in the player's install. gpl-defrag's help lines are written from
them, not copied.
