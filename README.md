# GPL Defrag

## GPL version of Defrag

Aims to be a 1:1 copy of Defrag

## Demos

Put demos in `~/.gpl-defrag/gpl-defrag/demos` (or your Quake 3 `baseq3/demos`) and pick one in the Demos menu, or type
`demo <name>` in the console. These play: Quake 3 and its mods, DeFRaG, OSP and CPMA included (`.dm_66` to `.dm_68`,
`.dm_71`), Quake Live (`.dm_91`), and QPub and gpl-defrag (`.dm_125`). The demo's map must be installed; for Quake Live
demos, point `fs_mapspath` at Quake Live's `baseq3` folder. Older Quake Live demos (`.dm_73`, `.dm_90`) don't play.

## Licence

gpl-defrag's code is GPL-2.0-or-later (`LICENSE`). The CGAZ HUD (`code/cgame/cg_cgaz.c`) comes from cgame_proxymod
and is GPL-3.0-or-later, so a build that contains it is distributed under GPL-3.0 (`code/cgame/IMPORT.md`).
