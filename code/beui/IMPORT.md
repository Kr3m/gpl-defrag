# Imported sources: the menus (`code/beui/`)

| | |
|---|---|
| Source | NOTQ3L, `git@github.com:Kr3m/NOTQ3L.git`, `code/gamecode/shared/` (`q3_ui/`, `be_ui/`, `qcommon/`, `game/bg_misc.c`, `game/bg_lib.c` and the headers they include, `cgame/tr_types.h`, `ui/ui_public.h`, `LICENSE`) and `code/gamecode/modes/q3/mode.h` |
| Commit | `4cc7cd34` |
| Imported | 2026-12-20 |
| Licence | GPL-2.0-or-later (Quake III Arena's q3_ui by id Software; OSP2-BE's BE UI, be v1.11, by the OSP2 / OSP2-BE authors, diwoc; NOTQ3L's changes by Kevin Remisoski (Kr3m)) |

The files are the ones NOTQ3L's q3 mode builds into its `ui` module (`shared_ui_SRC` in `sources.mk`), folders kept as
they are so the relative includes still work. The UI is built against these headers (its own `q_shared.h`,
`bg_public.h`), not gpl-defrag's game headers: they are NOTQ3L's and the UI's code needs their types. The copies of
`bg_misc.c` and `bg_lib.c` here serve the UI only (item and gametype names); the game and cgame use `code/game/`.

Changes made for gpl-defrag:

- `mode.h` is gpl-defrag's (NOTQ3L's q3 values, gpl-defrag's names, no factories).
- Left out: notql's Quake Live HUD editor (`beui_qlhud*`, `ui/ql_menufiles.c`) and its `ui_qlhudedit` command.
- The demo card (`be_demoscan.c`, `be_msg.c`) reads Quake Live and CPMA demos too, and the demo lists show every `.dm_*`.
- Names: QPub and NOT3W text replaced with gpl-defrag's; `GAME_VERSION` is gpl-defrag's (`baseq3-1`); the menu
  backgrounds are `gfx/be_ui/gd_menuback*` (`assets/scripts/gpl-defrag_ui.shader`); a map without a picture shows Quake
  3's `menu/art/unknownmap`.

The menus are then tailored for DeFRaG and CGAZ in gpl-defrag's own commits (`claude-notes/hud-ui.md`); `git log` from
the import commit on shows each change.

## Assets (`assets/`)

From NOTQ3L `assets/notq3l/` at `4cc7cd34`, made by NOTQ3L's own tools (its `assets/MANIFEST.md`), GPL-2.0-or-later:
the fonts `gfx/2d/*.cfg` and `gfx/2d/nq*.png` (`tools/ui/make-fonts.py`, DejaVu fonts; gpl-defrag keeps its own
`bigchars.cfg` and `numbers.cfg`), the button art `gfx/2d/hudres/rounded/` and the background
`gfx/be_ui/menuback.jpg` (`tools/ui/make-ui-theme.py`). The DejaVu fonts' licence (Bitstream Vera / public domain) allows
this; the atlases are pictures drawn from them.
