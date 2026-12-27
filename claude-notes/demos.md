# Demo playback

`demo <name>` and the demo menu play, in one build and with nothing to set (decision 2026-12-26, Kr3m: an exception to
"what DeFRaG lacks stays out"):

| Files | From | Read as |
|---|---|---|
| `.dm_68`, `.dm_66`, `.dm_67`, `.dm_71` | Quake 3 and its mods (DeFRaG, OSP), CPMA, Team Arena | the Quake 3 wire format, one for all of them |
| `.dm_91` | Quake Live | the engine's Quake Live layout (`MSG_SetQuakeLiveDemo`) |
| `.dm_125` | gpl-defrag, and QPub (NOTQ3L is its engine) | the engine's own |

Refused with "Protocol N not supported for demos": `.dm_73` and `.dm_90` (old Quake Live), `.dm_48` and older.
Playback only: recording and the network protocol are unchanged.

## How it works

- **Engine:** `demo_protocols[]` (`common.c`) lists what plays. `CL_GetValue` answers `demoPlaying_GPLDEFRAG` while a
  demo plays; that is how cgame knows (`cgs.demoFile`), and the only thing that lets it accept another game's
  `GAME_VERSION`. A live server never reaches the translation.
- **cgame, `code/cgame/cg_demo.c`:** the one place that turns another game's numbers into baseq3's: configstrings,
  items, weapons, powerups, events, means of death, game types, score commands. It sits in `trap_GetGameState`,
  `trap_GetSnapshot` and `CG_ServerCommand`, so the rest of cgame only sees baseq3.
- **Whose demo** (`CG_DemoTypeOf`): serverinfo `protocol 91` is Quake Live; configstring 20 starting with `cpma-` is
  CPMA and with `notq3l-` QPub; systeminfo `fs_game missionpack` is Team Arena; the rest use baseq3's numbers.
- **Layouts shared with the menu:** `code/game/bg_demo.h` (configstring indexes, score commands). The menu's card is
  read by `be_demoscan.c` with its own copy of the message reader (`be_msg.c`).
- **Stand-ins:** nailgun shows as plasma, prox launcher as grenade launcher, chaingun and heavy machine gun as
  machinegun; a frozen Quake Live player shows in the battle suit. Runes, kamikaze and the like are not drawn.
- `GT_RUN` has free for all's number; `CG_RunName` names it by the demo's game.

## Rules

- **Every snapshot is checked, a baseq3 one too:** a field cgame uses as an index or stops at (event, item, weapon,
  animation, client, model, sound, trajectory type) is mapped or made harmless in `CG_DemoEntity` and
  `CG_DemoPlayerState`. An event cgame has no case for must become `EV_NONE` there: cgame stops at an unknown one.
  A new event or index in cgame needs its check there.
- An entity's `event` counts even when its type is an event; both are translated.
- A command cgame doesn't know is not reported in a demo: the mods have their own.

## Data the player needs

- The demo's map. Missing, it stops with "This demo needs maps/…, which is not installed."; Quake Live's maps come
  from Quake Live's own `baseq3`, given as `fs_mapspath`.
- Demos are found in `<fs_q3path>/baseq3/demos` and `~/.gpl-defrag/gpl-defrag/demos`, not in `~/.q3a/defrag/demos`.

## Verified

- `tests/demos/run.py DEMO…` plays demos to their end, headless and muted; `--stand-in FILE.bsp` plays those whose map
  is missing inside another. No demo is in the repository: they hold real players' names.
- Fuzz targets `demo` (whole cgame), `demoscan` (the menu's reader; given real demos and `DEMOSCAN_PRINT=1` it prints
  their cards) and `msg` (both layouts).
- Not yet: any demo in its own map with real Quake 3 or Quake Live data, a demo recorded by DeFRaG, a match recorded on
  a QuakePub server (the `.dm_125` tested was recorded with NOTQ3L's own client, playing against itself on a free map).

## Known gaps

- CPMA duels: the menu's card shows no final score (CPMA doesn't send one the card reads).
- DeFRaG's timer in its own demos comes from its server commands and `stats[]`; not checked without such a demo.
