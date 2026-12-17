# Physics parity suite (step 5, proposal: waits for Kr3m's choice of harness)

**Goal (Kr3m, 2026-12-17):** the same start (origin, angles, velocity, state) and the same inputs reach exactly the
same destination at every frame rate, 125 fps to uncapped, and match DeFRaG 1:1, VQ3 and CPM. The same approach NOTQ3L
used against Quake Live, with DeFRaG as the reference.

## What "every frame rate" means here

The engine locks the tick (`sv_fps` 125, `pmove_fixed` 1, `pmove_msec` 8). Pmove then always steps 8 ms, whatever the
client's frame rate, so one input script must give one result at every fps: the suite proves it. DeFRaG at 125 fps runs
the same 8 ms steps, so **the reference is DeFRaG at 125 fps** (or `pmove_fixed 1`, `pmove_msec 8`). DeFRaG at 333 fps
gives other jump heights on purpose (3 ms steps); that is not a target unless Kr3m says so.

## Harness options

DeFRaG's physics are in `qagame.qvm` / `cgame.qvm`, and this engine loads native modules only.

**A. A test-only QVM build of gpl-defrag's own engine (recommended).**
- `make -C engine QVM_TESTS=1` builds `gpl-defrag-qvmtest.ded.x64` in its own folder, with Quake3e's QVM interpreter and
  JIT turned back on (their sources are still in `engine/code/qcommon`, only compiled out by `NOTQ3L_NATIVE_ONLY`).
  Its own build id; never packaged or installed, like NOTQ3L's `TICK_TESTS`.
- It runs DeFRaG's `qagame.qvm`, read at run time from the player's `zz-defrag_vm_191.pk3` (never copied), and then
  gpl-defrag's native `qagame`, on the same map in the same engine. Collision, timing and the server frame are the
  same code, so any difference is game physics.
- Test-only hooks in that build: a scripted client whose usercmds (move, angles, buttons, weapon, `serverTime`) come
  from a file at any command length (8 ms = 125 fps down to 1 ms and jittered for uncapped), and a per-frame dump of
  the player state (origin, velocity, ground, `pm_flags`, `pm_time`, events).
- Headless by nature (dedicated server, no window, no sound), fast, deterministic. Spike first: DeFRaG 1.91.31's
  qagame must start in this engine (game syscalls are Quake3e's, NOTQ3L only appends).

**B. oDFe running DeFRaG.** Local clone `/home/kevin/GitHub/oDFe` (RemyTek, `7da03278`), built in a scratch folder.
- The engine players use with DeFRaG, but it cannot take scripted per-frame inputs: it needs a patched copy, or demos,
  which replay rather than re-simulate. Its collision and frame timing are another engine's, so a difference may not
  be physics. Needs a client under Xvfb per run, slower.
- Worth keeping as a later cross-check of a few runs, and as the source of DeFRaG's full `cvarlist` (`defrag-cvars.md`).

## Scenarios (each in VQ3 and CPM, each at 125, 142, 166, 200, 250, 333, 500, 1000 fps and uncapped)

Standing, walking and crouch walking; jumps, double jumps (CPM), crouch jumps; step-ups (18 units) and stairs; strafe
jumps, circle jumps, bunny hops; CPM air control and crouch slide; ramps, slopes, ramp jumps and slick surfaces; jump
pads, velocity pads and teleporters (speed kept); falls, landing and fall damage; overbounces; wall and ceiling
contact; ladders; water, slime and lava, swimming; rocket, plasma, grenade and BFG jumps and climbs, self and splash
knockback, quad and haste; weapon switch and fire timings that weapon jumps depend on; the grappling hook (`df_hook`).
Each scenario names its map and start; maps are DeFRaG maps from the player's install or small test maps built here.

**Pass:** per frame, gpl-defrag's state equals DeFRaG's exactly (bit for bit; a tolerance only where Kr3m agrees), and
gpl-defrag's final state is the same at every fps.

## Running and reports

- Headless (dedicated server, or `scripts/headless.sh` for client checks), muted (`s_initsound 0`), never a window on
  the user's screens or focus taken, never the primary monitor. Every test process is started with `setsid`, killed by
  its PID or process group after the run, and `pgrep` confirms none is left.
- Each test gets its own PDF report with its own themed cover, plus one overall report. Reports name Kevin Remisoski
  (Kr3m) as the author and never credit AI.
