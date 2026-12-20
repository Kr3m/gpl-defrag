# Imported sources

Every source copied into NOTQ3L, with the commit it came from. Copies are independent: nothing here is
linked to, included from or built against the place it was copied from.

## Quake3e (the engine)

| | |
|---|---|
| Source | Kevin Remisoski's fork of Quake3e, `git@github.com:Kr3m/Quake3e.git`, branch `customEnts` |
| Commit | `8209fb469580fba7a49ddd78b2aa0191563b91d4` (2026-12-04, "Merge branch 'master' into customEnts") |
| Upstream | Quake3e (`ec-/Quake3e`); the last upstream commit merged into the fork is `93a40f91` |
| Imported | 2026-12-08, NOTQ3L commit "Import Quake3e 8209fb46", unmodified |
| Licence | GPL-2-or-later (`COPYING.txt`); vendored libraries keep their own (libjpeg, libogg, libvorbis, SDL2, neon) |
| How | `git archive` of the commit: tracked files only |

Where it went: the repository root (`Makefile`, `CMakeLists.txt`, `COPYING.txt`, `id-readme.txt`,
`cmake_modules/`, `code/`, `tools/`, the two macOS scripts). The engine's `README.md`, `BUILD.md` and
`docs/` are in `docs/quake3e/`.

Left out:

- `.gitignore` (NOTQ3L has its own).
- `.github/workflows/build.yml` (upstream's CI; NOTQ3L adds its own when it has one).
- Everything untracked in the fork's folder, among it `Makefile.local` (extra link flags), `build/`
  and IDE folders.

Fork-only changes against upstream that came with it: `code/libneon/` and `code/client/cl_neon.*` in
place of libcurl (`USE_NEON`), and the `.ent` entity override (`sv_entityPath`,
`SV_GetCustomEntityString`).

The files are stored byte for byte as in the fork, CRLF line endings included (`.gitattributes`:
`* -text`).

Changes made after the import are NOTQ3L's own and marked `NOTQ3L` in the code; `git log` from the
import commit on shows them.

## dav1d, libopus and nestegg (the WebM cinematic decoders)

Imported 2026-12-10 on the user's go ("AV1 with dav1d"), replacing libtheora 1.2.0, which was imported
earlier the same day and removed with the switch from `.ogv` to `.webm`.

| | dav1d | libopus | nestegg |
|---|---|---|---|
| What | AV1 video decoder | Opus audio decoder | WebM (Matroska) demuxer |
| Source | VideoLAN, `https://downloads.videolan.org/pub/videolan/dav1d/1.5.5/dav1d-1.5.5.tar.xz` | Xiph.org, `https://downloads.xiph.org/releases/opus/opus-1.6.1.tar.gz` | Mozilla, `https://github.com/mozilla/nestegg`, tarball of the commit |
| Version | 1.5.5; SHA-256 `ca96b1d0ba3f01f55de7231d775892b64994ba061aaeeaaa4f662a390b3abf9e`, matching VideoLAN's `.sha256` | 1.6.1; SHA-256 `6ffcb593207be92584df15b32466ed64bbec99109f007c82205f0194572411a1`, matching Xiph's `SHA256SUMS` | commit `767aab25013acefbdcc6d68a2a7a2c9081303e3f` (2026-09-16; nestegg has no releases); tarball SHA-256 `bd597e86e5a7c00171aa56d914501e3f597ea46dbc7d432324e97da94a8a4b5e` |
| Licence | BSD-2-Clause (`code/libdav1d/COPYING`) | BSD-3-Clause (`code/libopus/COPYING`) | ISC (`code/libnestegg/LICENSE`) |
| Where | `code/libdav1d/src/` (C, `x86/` NASM and its C glue, `ext/x86/x86inc.asm`, `win32/thread.c`), `code/libdav1d/include/{dav1d,common}/` | `code/libopus/{celt,silk,silk/float,src,include}/` | `code/libnestegg/src/nestegg.c`, `code/libnestegg/include/nestegg/nestegg.h` |

All unmodified. NOTQ3L's own files beside them stand in for what meson generates:
`code/libdav1d/config.h` (8-bit only; x86_64 assembly when the Makefile defines `NOTQ3L_DAV1D_ASM`),
`code/libdav1d/config.asm` (x86_64, Linux and Windows) and `code/libdav1d/vcs_version.h`.

Left out: dav1d's 10/12-bit (`*16_*.asm`) assembly, the ARM, LoongArch, PowerPC and RISC-V code, the
`dav1d` tool, tests, docs, meson files; libopus's fixed-point and DRED/OSCE/LPCNet code, the x86 and ARM
intrinsics, demos and tests, every build system; nestegg's tests, docs and autotools. Built by the
`Makefile` (`AV1OBJ`) into the client on both platforms. dav1d's assembly needs NASM (2.14 or later);
without it, or with `USE_DAV1D_ASM=0`, dav1d builds as plain C, about four times slower (1080p30 then
no longer decodes in real time on an 8-core machine).

## NOT3W (the game code of the `not3w` mode)

| | |
|---|---|
| Source | Kevin Remisoski's Quake 3 mod NOT3W, `/home/kevin/GitHub/NOT3W` (read-only reference `tmp/NOT3W`) |
| Commit | `af03e5106387c79fbca6c5bab6e8a525aafd3e90` (2026-12-07) |
| Imported | 2026-12-08, NOTQ3L commit "Import NOT3W af03e51 game code", unmodified except as listed below |
| Updated | 2026-12-11, to `6a5a758`: `g_botAware` (`2b1b629`), the only game code changed since |
| Licence | GPL-2 (`code/gamecode/shared/LICENSE`); Unlagged (Neil Toronto) GPL-2-or-later; OSP2-BE-derived cgame and `be_ui` GPL-2 |
| How | `git archive` of `code/game`, `code/cgame`, `code/q3_ui`, `code/be_ui`, `code/qcommon` and `LICENSE` |

Where it went: `code/gamecode/modes/not3w/{game,cgame,q3_ui,be_ui,qcommon}`, plus the two headers of
`code/ui` the built code includes (`keycodes.h`, `ui_public.h`) in `code/gamecode/modes/not3w/ui/`;
moved whole to `code/gamecode/shared/` in step 6 (2026-12-09), when the q3 mode became its second user.

Left out:

- The three QVM syscall stubs `code/{game,cgame,q3_ui}/*_syscalls.asm` (NOTQ3L builds no QVM).
- The rest of `code/ui` (Team Arena UI, not built by NOT3W), `assets/` (335 MB, loaded from the player's NOT3W
  install instead), `build/` (QVM tools, pk3s), `docs/`, `not3w-maps/`, `n3w-maptools/`, `ui/`, and
  everything untracked in NOT3W's folder.

## Team Arena menu runtime (Quake Live's scripted HUD and scoreboards in notql)

| | |
|---|---|
| Source | id Software's Team Arena menu code as kept in NOT3W (`tmp/NOT3W`), commit `6a5a758` |
| Files | `code/ui/ui_shared.c`, `code/ui/ui_shared.h`, `ui/menudef.h` → `code/gamecode/shared/ui/` |
| Imported | 2026-12-12, unmodified in the import commit; changes after it are NOTQ3L's, marked `NOTQ3L` |
| Licence | GPL-2-or-later (id Software's headers kept) |

Only the generic constants of this `menudef.h` (item types, alignments, styles, feeders) are used: they are the
same numbers as in Quake Live's. Quake Live's ownerdraw and flag numbers differ and are read by name from the
player's own `ui/menudef.h` at run time, never copied here.

## id's cgame (NOTQL's client module)

| | |
|---|---|
| Source | the cgame kept in NOT3W's `foundation-core` (`tmp/NOT3W/tmp/3w/foundation-core/code/cgame`): id Software's, with ec-'s baseq3a changes |
| Commit | `3607450` of that repository |
| Files | `code/cgame/*.c`, `*.h` → `code/gamecode/modes/notql/cgame/` |
| Imported | 2026-12-16, with NOTQ3L's changes already in it |
| Licence | GPL-2-or-later (id Software's headers kept) |

It replaces the OSP2-BE derived cgame in `notql` only; nothing of OSP2-BE is in that folder. What NOTQ3L wrote itself
(thaw bars, Freeze Tag, A&D, Unlagged's client side, Quake Live's HUD and demos) was moved onto it.

## q3lgbot (the dark menu theme, the Quake Live HUD layout, art scripts)

| | |
|---|---|
| Source | Kevin Remisoski's LG Trainer, `/home/kevin/GitHub/q3lgbot` (read-only reference `tmp/q3lgbot`) |
| Commits | `30d19ad3` (dark menu theme), `b8bd8cdf` (HUD images), `93825212` (HUD config); read at `fed51a1c` (2026-12-09) |
| Imported | 2026-12-09, step 17 |
| Licence | GPL-2-or-later (q3lgbot `COPYING.txt`); the ui and cgame code it patches is OSP2-BE's, GPL-2 headers |

- The code half of `30d19ad3` (`code/mod/{be_ui,q3_ui,cgame}`) applied as a patch to
  `code/gamecode/modes/not3w/{be_ui,q3_ui,cgame}` (now `shared/`): 24 files. Left out: `beui_lgtmatch.c` (an LG Trainer
  screen NOT3W does not have). One hunk of `beui_settings_data.c` was redone by hand. `gfx/lgt/` became
  `gfx/notq3l/`, the `LGT:` markers `NOTQ3L:`.
- `scripts/make-ui-theme.py` → `tools/ui/make-ui-theme.py` (NOTQ3L's paths, title and mark).
- The HUD part of `scripts/make-fallback-assets.py` → `tools/ui/make-hud-art.py` (dark colours, own
  emblem, spawn protection icon added; the beam, floor marks and sound left out).
- `font_sheet` / `write_font` of `scripts/make-product-art.py` → `tools/ui/make-fonts.py` (shared
  images, the whole OSP2-BE font table).
- `assets/hud/lgtrainer.cfg` → `assets/notq3l/hud/notq3l.cfg` (ammo instead of LG accuracy, no `+acc`
  panel, powerups and spawn protection added).

Every image and font those scripts write is drawn from numbers and DejaVu glyphs; no file of a game,
of OSP2-BE's asset folder or of q3lgbot's `assets/` is copied.

Step 6 (2026-12-09), read at `c0a35c2b`: install detection from `code/qcommon/files.c`
(`FS_SourcePathValid`, `FS_SourceInLibrary`, `FS_VdfToken`, `FS_SourceFromLibraryFolders`,
`FS_FindSourcePath`) → `code/qcommon/fs_install.c` (renamed, one table row, a guard for a zero token
size), and `Sys_SteamRootPath` from `code/unix/unix_shared.c` and `code/win32/win_shared.c`.

Step 7 (2026-12-09): Quake Live maps, from `9fc3286a` (BSP v47 in `qfiles.h`, `cm_load.c`, the three
`tr_bsp.c`) and `b0ebdbba` (`code/renderercommon/tr_ql_ads.h`; the ad lump in each `tr_bsp.c`,
`tr_world.c`, `tr_local.h`; `novlcollapse`, `nodefault`, `depthTest` in each `tr_shader.c`), applied as
patches; the `novlcollapse` / `nodefault` hunk redone by hand; `LGT` markers became `NOTQ3L`.

Step 8 (2026-12-09): `code/gamecode/shared/hitbox.h` from `code/mod/qcommon/lgt_capsule.h` (at
`a413a947`; shape from `dacf28db` and `1d499c22`), renamed to `HB_`, with the part hit returned; the
two `G_TimeShiftClient` changes and the `CL_Frame` order from `cbab337e`, applied by hand.
`code/qcommon/cm_hitshape.c` is new, written for NOTQ3L from the same description.

Step 14 (2026-12-09), at `78909db2` (2026-12-08, GPL-2-or-later), read with `git show`:
`tools/weapons/{make-weapon.py,README.md,example.json,test_make_weapon.py}` copied, then changed: the
MD3 writer is loaded from `tools/assets/md3model.py`, a `folder` key, an `install` action, NOTQ3L's
paths in the README. `scripts/make-custom-assets.py` split in two: `tools/assets/md3model.py` (its
`hand_axis`, `hand_tag` with the placement as arguments, `normal_code`, `Mesh`, `md3`, `save_tga`) and
`tools/weapons/lightning.py` (the Lightning Gun: `gun_meshes`, textures, beam, sounds; `lgtc_` became
`nq_`, `gfx/lgtcustom/` became `gfx/notq3l/lightning/`, the two shader scripts became
`scripts/notq3l_lightning.shader`). Left out: the rest of q3lgbot's asset sources (`lgtcustom`,
`lgtrainer` names, `fs_assetSource`). Output checked against q3lgbot's committed set of the same commit:
sounds, textures and the hand model byte for byte equal, the gun model equal except its shader names.

## Freeze Tag 1.51b (frozen bodies under fire)

| | |
|---|---|
| Source | Doolittle's Freeze Tag, `/home/kevin/GitHub/freezese` (read-only reference `tmp/freezese`), `1669dcc` |
| Licence | none stated: no code copied |

- `g_freezePush` 1 matches its `DamageBody` and `G_BounceItem` by behaviour: the knockback formula is Quake 3's, the
  24 ups hop, the mass of 300 on its list of maps and the stop on landing are its numbers. Written anew in `G_FreezeHit`
  (`g_freeze.c`) and `PM_Friction` (`ql_bg_pmove.c`).

## kftag (last player standing; spawn protection)

| | |
|---|---|
| Source | KFtag, `/home/kevin/GitHub/kftag` (read-only reference `tmp/kftag`), `fixSkywardBug` at `c1873c4` (2026-12-09) |
| Licence | GPL-2 (`COPYING.txt`) |

- Spawn protection (`PW_SPAWNPROTECTION`, `g_spawnProtection`, no damage either way, drawn on model,
  weapon and HUD) was already in NOT3W `af03e51` and matches kftag's; nothing copied.
- Last player standing: written anew after kftag's `CheckLastPlayerAlive` / `lastplayer` server command
  (`code/game/g_freeze.c:1288`, `code/cgame/cg_servercmds.c:2125`) as
  `code/gamecode/shared/game/g_laststand.c` and the cgame's `lastplayer` handler. kftag's code
  keeps its state in function statics across maps; NOTQ3L's lives in `level`.
- kftag's Freeze Tag gametype itself is not imported (NOT3W has none).
- Return the Flag (2026-12-12): kftag's flag state tracking, `code/game/g_rtf.c` (last changed `f0f81bd`, 2026-04-16), its
  grab rule in `bg_misc.c` and its call sites, ported to `code/gamecode/shared/game/g_rtf.c` as CTF with `g_rtf`. Changed: NOTQ3L
  style, no debug prints, one `RTF_NotifyFlagDropped` at every drop site in place of `RTF_PlayerDied` / `RTF_LinkDroppedEntity`,
  `RTF_ResetTeam` and `RTF_Frame` added.

## Challenge Quake 3 (CNQ3): techniques and numbers for the renderers

| | |
|---|---|
| Source | CNQ3 by Gian 'myT' Schellenbaum, `https://bitbucket.org/CPMADevs/cnq3`, read from the user's copy in `tmp/cnq3` at `ef32da8` |
| Licence | GPL-2-or-later (`COPYING.txt` and each file's header) |
| Taken | 2026-12-12: the mip filter weights (Lanczos 3 and 4, Mitchell-Netravali, Blackman-Harris, bilinear) and the light-linear mip method of `r_mipGenFilter` / `r_mipGenGamma`, rewritten in C as `code/renderercommon/tr_mipgen.c`; no file copied |

## SMAA 1.0 (from CNQ3)

| | |
|---|---|
| Source | SMAA by Jorge Jimenez, Jose I. Echevarria, Belen Masia, Fernando Navarro and Diego Gutierrez (`http://www.iryoku.com/smaa/`), as shipped in CNQ3's `code/renderer/shaders/grp/smaa.hlsli`, `smaa_area_texture.h` and `smaa_search_texture.h` at `ef32da8` |
| Licence | MIT; the text is in each file's header |
| Taken | 2026-12-12: `code/rendererd3d12/d3d12_smaa.c` (the shader as a C string, comments removed), `code/renderervk/shaders/smaa.glsl` (the same text as a GLSL include, compiled into `shaders/spirv/shader_data.c`) and the two lookup-texture headers, unchanged, in `code/renderercommon/` |

## stb_truetype 1.26 (TrueType fonts)

| | |
|---|---|
| Source | Sean Barrett's stb, `stb_truetype.h` v1.26 (stb commit `5736b15`), copied from a local checkout |
| Files | `code/libstb/stb_truetype.h`, unmodified (sha256 `a34d8d53…f925`) |
| Imported | 2026-12-12 |
| Licence | MIT or public domain, the user's choice (text at the end of the file); GPL-2 compatible |

Used by `code/renderercommon/tr_font.c` to rasterise `.ttf` fonts (Quake Live's, from the player's install) for
every renderer. Only a game install's paks or NOTQ3L's own pak may supply a `.ttf` (`FS_PathHides`, `files.c`):
stb_truetype is not hardened against hostile fonts.

## N3ur0T1C and ONNX Runtime's C API headers (the lag harness)

**Removed from gpl-defrag (2026-12-20, Kr3m):** the `NNBOT` build, its engine hooks and `code/libonnxruntime/`. The
record below is NOTQ3L's.

| | |
|---|---|
| Source | Kevin Remisoski's LG Trainer, `/home/kevin/GitHub/q3lgbot` (read at `6528ec98`): `code/mod/qagame/g_nnbot.c`, `g_nninfer.c`, `g_lgt.c`; its vendored `code/mod/thirdparty/onnxruntime/` |
| Imported | 2026-12-13 |
| Licence | GPL-2-or-later (q3lgbot); ONNX Runtime's headers MIT (`code/libonnxruntime/LICENSE`), GPL-2 compatible |

- `code/gamecode/shared/cgame/cg_nnbot.c` rewrites the bot's observation (version 4, 84 inputs), reaction delay,
  model loading and sampling, and the mouse-count hand for a client's cgame. Built only by `make NNBOT=1`.
- `code/libonnxruntime/onnxruntime_c_api.h`, `onnxruntime_ep_c_api.h` (API 23), unmodified. The runtime library and the
  model (`lgbot-v1`, update 633) are not in the repository: the harness reads them from folders it is given.
