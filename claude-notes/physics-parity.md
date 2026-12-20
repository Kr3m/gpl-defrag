# Physics parity suite (step 5)

**Goal (Kr3m, 2026-12-17):** the same start (origin, angles, velocity, state) and the same inputs reach exactly the
same destination at every frame rate, 125 fps to uncapped, and match DeFRaG 1:1, VQ3 and CPM. The same approach NOTQ3L
used against Quake Live, with DeFRaG as the reference.

## What "every frame rate" means here (decision 2026-12-18, Kr3m)

The engine locks the tick (`sv_fps` 125, `pmove_fixed` 1, `pmove_msec` 8). Pmove then always steps 8 ms, whatever the
client's frame rate, so one input script must give one result at every fps: the suite proves it. **The reference is
DeFRaG at 125 fps** (8 ms steps, as `pmove_fixed 1`, `pmove_msec 8`). DeFRaG at 333 fps gives other jump heights on
purpose (3 ms steps); that is not a target.

## Which input a step uses (decision 2026-12-20, Kr3m: "as long as the movement code has parity and is locked to 125 rule")

DeFRaG at 125 fps moves each 8 ms step with the input read at the end of that step. The server (`ClientThink_real`,
`g_active.c`) and prediction (`cg_predict.c`) round a command's time **up** to 8 ms, so above 125 fps the command from
a step's first millisecond runs it: input up to 7 ms older than DeFRaG's. **To build with the suite:** round **down**
in both places, so the command at the end of each window runs the step; the 125 Hz lock (engine) is untouched. Folded
commands carry buttons only (NOTQ3L `4dab3d73`, without unlagged, which gpl-defrag removed), never movement. With it: NOTQ3L
`3fc80bdb` (each 8 ms step of a long command starts from the command as sent, no `upmove = 20`), backed by a hitch
scenario. Checked by the same script at every fps against oDFe.

## The reference: a test-only oDFe running DeFRaG (decision 2026-12-18, Kr3m)

gpl-defrag is native only, so DeFRaG 1.91.31's `qagame.qvm` runs in another program: oDFe (`7da03278`, GPL-2.0), the
engine DeFRaG players use, patched with test hooks. It is a test tool only: never shipped, packaged or installed, and
none of its code goes into gpl-defrag (Kr3m: oDFe is not used for the game).

- `tests/odfe/build.sh <clone>` builds it from Kr3m's clone `/home/kevin/GitHub/oDFe` at `7da03278`, exported with
  `git archive` into the git-ignored `tests/work/odfe`; the clone is never built, patched or run in place. The project keeps only the suite's patch
  and scripts.
- Runs as a dedicated server: no window, no sound. DeFRaG's base pk3s (`zz-defrag_*_19x.pk3`) and the maps are read at
  run time from the player's install through links in the work folder, never copied; no player config is loaded.
- The patch adds what oDFe lacks: a scripted client (a server-side client with no network, whose usercmds, move,
  angles, buttons, weapon and `serverTime`, come from an input file), and a dump of its player state after every
  command (origin, velocity, view angles, ground entity, `pm_flags`, `pm_time`, events, floats as exact bits).
- The same build, run as a client under `scripts/headless.sh`, gives DeFRaG's full `cvarlist`
  (`tests/cvars/make-reference.sh`, `defrag-cvars.md`).

## Our side

A test-only build of our engine (`make -C engine PARITY_TESTS=1`, its own output folder, never packaged) gets the same
two hooks, with the same input and dump formats, and runs gpl-defrag's native `qagame`. The suite runs each scenario
in both, compares the dumps frame by frame, and runs our side again at every fps.

## Order of work

1. Spike: the patched oDFe server loads DeFRaG's `qagame.qvm` on a DeFRaG map, the scripted client spawns and moves,
   and the dump is written. DeFRaG may want things a real client sends (userinfo keys, `begin`); the patch supplies
   them.
2. The same hooks in our `PARITY_TESTS` build; one scenario (a standing jump, VQ3) compared end to end.
3. The scenarios below, VQ3 and CPM; then the reports.

## Known risk: QVM float arithmetic

DeFRaG's QVMs come from q3lcc, where `double` is 32 bits and every floating constant is a float; `sqrt`, `sin`, `cos`,
`atan2`, `floor` and `ceil` are engine calls whose double result comes back rounded to float. A native build works in
double wherever a constant such as `0.1`, a `double` variable or a libm result enters an expression, so a value can
round differently. Single float operations match exactly. Places to expect it: decimal constants in `bg_pmove.c`,
`bg_phy.c` and `bg_slidemove.c`, and `atof` in `bg_lib.c` (its fraction is a `double`), which parses map keys. The
suite finds what differs; the fix goes into the shared code (float constants and temporaries), or
`-fsingle-precision-constant` if that covers it.

## Scenarios (each in VQ3 and CPM, each at 125, 142, 166, 200, 250, 333, 500, 1000 fps and uncapped)

Standing, walking and crouch walking; jumps, double jumps (CPM), crouch jumps; step-ups (18 units) and stairs; strafe
jumps, circle jumps, bunny hops; CPM air control and crouch slide; ramps, slopes, ramp jumps and slick surfaces; jump
pads, velocity pads and teleporters (speed kept); falls, landing and fall damage; overbounces; wall and ceiling
contact; ladders; water, slime and lava, swimming; rocket, plasma, grenade and BFG jumps and climbs, self and splash
knockback, quad and haste; weapon switch and fire timings that weapon jumps depend on; the grappling hook (`df_hook`).
Each scenario names its map and start; maps are DeFRaG maps from the player's install or small test maps built here.

**Every movement mechanic and every movement option (Kr3m, 2026-12-20: "bunny hop, strafe, EVERYTHING").** Beyond the
list above: wallbugs (`g_killWallbug`), every overbounce kind (jump, fall, slide, teleporter) with each `df_ob_*`
(`AllSlopes`, `Fast`, `KillOBs`, `OffsetStartPosZ`, `OffsetStopPosZ`), movers and `df_ndm_nomover`, teleporters and
`df_ndm_noteleport`, weapon sets and pickups (`df_ndm_weaponsSet`, `df_ndm_weaponsPickup`), lightning-gun knockback
(`df_lg_Knockback`), `g_speed`, `g_gravity`, `g_knockback`, `g_quadfactor`, `df_promode`, each `defrag_mode`,
`defrag_gametype` and `defrag_obs` value, and multiplayer interference (`df_mp_InterferenceOff`). Every DeFRaG cvar
that reaches pmove, knockback or the move-related game logic gets a scenario at its default and at least one other
value; the list is checked against the cvarlist (`tests/cvars/defrag-1.91.31.tsv`) so none is missed. The one
reference is DeFRaG at exactly 125 fps (Kr3m, 2026-12-20: what DeFRaG does above 125 does not matter).

**Pass:** per frame, gpl-defrag's state equals DeFRaG's exactly (bit for bit; a tolerance only where Kr3m agrees), and
gpl-defrag's final state is the same at every fps.

## Running and reports

- Headless (dedicated server, or `scripts/headless.sh` for client checks), muted (`s_initsound 0`), never a window on
  the user's screens or focus taken, never the primary monitor. Every test process is started with `setsid`, killed by
  its PID or process group after the run, and `pgrep` confirms none is left.
- Each test gets its own PDF report with its own themed cover, plus one overall report. Reports name Kevin Remisoski
  (Kr3m) as the author and never credit AI.

## Later: VQL and PQL (decision 2026-12-20, Kr3m)

After the suite: Quake Live's two race physics as `df_promode 2` (VQL) and `3` (PQL); 0 (VQ3) and 1 (CPM) stay exactly
DeFRaG's, and the same physics cvars apply to all four. The reference: NOTQ3L's Quake Live movement
(`code/gamecode/shared/game/ql/`, qalive's reconstruction, checked bit for bit against the player's own retail Quake
Live game module by NOTQ3L's `test-qlmove`, which loads it as a black box and never ships it). Before importing: the
licence of qalive's reconstruction (NOTQ3L's `ql/SOURCE`), and PQL's settings (Quake Live's `pmove_*` values for PQL
race).
