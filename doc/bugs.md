# Bugs
Bugs, failing and flaky tests, and play test findings. New features are in [todo.md](todo.md), refactors
and optimizations in [refactors.md](refactors.md). Fixed items move to [done.md](done.md), with a line on the
cause and the fix.

**Contents:**
- [Tests](#tests): [Flaky broken tests](#flaky-broken-tests), [Test fixes](#test-fixes), [Game tests to reduce](#game-tests-to-reduce), [Other test failures](#other-test-failures)
- [Play test findings](#play-test-findings)
- [Game bugs](#game-bugs): [Terrain, lods and lighting](#terrain-lods-and-lighting), [Rendering](#rendering), [UI, editor and input](#ui-editor-and-input), [Memory and shutdown](#memory-and-shutdown), [Gameplay and physics](#gameplay-and-physics), [Generation and towns](#generation-and-towns), [XR](#xr), [Platforms](#platforms), [Zixel](#zixel)

## Tests
Failing and flaky tests. Each: what fails, solo or only under load, what's known.

### Flaky broken tests
Current nightly/release blockers; keep intermittent entries here until a full github run passes.
No current entries. Keep intermittent entries here until a full GitHub run passes; the fixed terrain-face regression and
its fresh CPU/GPU playtests are recorded in [done.md](done.md).

### Test fixes
Failing tests from full runs, worked through slowly; making tests smaller and faster is ongoing too (onboarding
section 7, doc/engine/tests.md). Each: what fails, solo or only under load, what's known.
- xr stick facing a flat wall directly: the body's own shallow collision bounds can put the near-plane probe in the
  wall even with no stick lead; the original angled staircase wall doesn't. Head-in-wall fading is still not done
  (doc/tech/vr.md): decide the body clearance / fade behavior together and give direct penetration and recovery a test
- town_view (2026-11-28, solo, some seeds, i.e. 619665966 and 723353684): "no town in the player's region"; HEAD
  before the day and night work fails seed 619665966 too, its towns' generation, not rendering
- chunk_mesh_flicker, stream_seams: rare seams left, doc/plans/chunk_lods.md
- zeland's tests (2026-11-29): tst.sh ran zoxel's binary for every zox_tst_game till now, so these were never run on
  zeland's. poly_character stalls "waiting for: the character to land on the island" (a capsule on a poly terrain,
  never grounded at rest); zeland_player_views: "[player_view_1.ppm] is one colour", the second view shows nothing.
  ci tests zoxel only, run them with `zox_tst_game=zeland bash bsh/tst.sh <name>`
- aesthetic_town, aesthetic_particles: the player spawns after ~80s (far 16), slower since b53bd6fac's light budgets
- coop_pause: its shared canvas only sometimes takes a low id (logged), a sure way needs flecs: ask first
- worlds: tests on the whole game get a random world each run, so some fail only on some worlds; give a test a seed
  (zox_tst_seed in its setup, as vegetation_chunks) where its check needs a kind of land
- making them faster: the biggest test times first, a world of their own or the void where they don't need a player
  (onboarding "Small and fast"), keep the latest times to compare (doc/results.md, by module: done to ui)
- every realm's wave function collapse (4 chooks, 4 pengus) takes ~2.6s of a debug realm's ~3.5s, in an observer on
  the main thread (models/eve/wfc.c): every test with a game or the void waits on it. On worker threads (a system, or
  the 8 models in parallel) it'd be a fraction: ask first, it changes how model nodes run

### Game tests to reduce
Game flow tests failing in full runs (local or ci), made game tests (`zox_tst_set_game`, out of `tst.sh all`,
`bash bsh/game_tests/run.sh <name>` runs one). Each needs a minimal test of the same check (doc/plans/tests.md,
doc/howto/tests.md), then the bug fixed there; the game test stays a tool, or goes if the minimal one covers it.
- item_split: its stack split on an inventory window alone (no pause, no game). Its pause never came (every run):
  it paused while the game was still in play begin, ignored; it now waits for the game playing
- lod_swap: "[1] times a chunk drew nothing the frame after it drew (a hole)". One chunk in a chunk3 parent
  (zox_tst_chunk3_parent_ready) swapped between lods by hand, checked to draw something every frame
- place_hit: "it never swung (aimed at the ground? stage [2])". A void player (zox_tst_void_setup) holding a block,
  its place action triggered: it swings, whatever's under it
- navigator: "Start again didn't resume the game, the pause menu gone". With item_split's pause menu test: its Start
  button pressed by a navigator, the player state back to playing
- walk_bob: "the head turned [37] times in [11.6] steps, more than down and up once each". A body in the void walked
  at a set speed by the test clock (fixed dt), its head's bob counted per step
- block_vox_hits: 17 of 37, "a ray at door [0]'s top from the side [1 0] hit [door filler], not its top". A door
  block vox in an air chunk, rays at each face set by hand (no town or npcs)
- furniture_rotation: "a ray onto bed [2]'s base hit [none] at [27.86] blocks". A bed vox in an air chunk at each
  rotation, rays at its base
- coop_homes: "player [2] spawned [1.6] blocks from the closest home's door". The spawn spot picked for a player
  from a town map set by hand (its function, no second player or split screen)
- physics_turn: "by physics it fell behind the mouse [0.195] of [0.640]". A body turned by physics at a fixed dt
  (physics/tst/common.c) against the angle the mouse asks for
- xr_body: "looking about the feet moved [0.048338]"; xr_lean: "the eyes went into the body [5] frames". The xr
  body in the void (zox_tst_void_setup with the xr sim's head), the head turned and leant by hand, feet and eyes
  checked, no menus or game
- xr_play: "still dark playing [0.54]". The fade from the menus into play on its own: the eyelids' state at play
  begin, stepped by frames
- split_screen_game (ci, killed at 200s): two players from the menus into a game, "No Mouse Found on player"
  (controllers/sys/game.c) logged. A second player's devices and canvas spawned alone, then its split view checked
- block_crack_light (ci only, llvmpipe): "it never got its crack vox drawn and seen (stage [2])". A crack vox in an
  air chunk lit by hand (vodes3/fun/lights.c), its face lights read, no player or test level
- block_break_player (ci, now and then): "break [4] still has voxel [45] and GPU faces [0] after five seconds". A
  block hit to breaking in an air chunk (its health, the chunk's edit and its gpu mesh), no player or game
- feet_planted (ci, now and then): "walking, the feet stayed planted [0.171469]". A body walked at a set speed in the
  void by the test clock, its feet's steps checked
- dialogue_aim (ci, now and then): "the view is [2.39] degrees off the npc's head's middle". The view's aim at a
  head from a body and a camera placed by hand, no npc spawning or talking
- third_person_inputs (ci, two runs): "touch dragged right turned the view [-0.22] radians right". The orbit
  camera's turn from a drag set by hand, its sign and size, no level or player spawn
- town_view (ci, and some seeds, Test Fixes above): "no town in the player's region". A seed with a town by its
  start (zox_tst_seed), or the town's generation checked on a region set by hand, then its view
- particles_render (ci, once): "the particles weren't drawn: [782] magenta pixels, [782] before". Particles
  spawned in front of a camera in the void, their pixels read, no game or player
- realm_pause (ci, once): "resumed, the screen's middle is black [32.7]". A realm's clock paused and resumed on its
  own (realm_clock), what draws after, without the pause menu's flow

### Other test failures

- tst.sh removes /tmp/zoxel_nosaves_<pid> folders whose pid isn't alive: in a sandbox with its own pid namespace
  (codex exec) every other running test's pid looks dead, so a parallel test lost its save folder mid run
  (coop_respawn_navigator, 100 save errors, 2026-11-26)
- tst block_vox_hits failed once on vulkan (15 of 72 rays at doors' tops), then passed 4 times; once on gl (6 of 72)
- Block voxes never spawn on the test level (zox_tst_level_setup: BlocksSpawned stays off, even in the player's
  chunk), so tests of them use a game (tst doors) or a no-player world of their own (gravity_cube_vode)
- perf_stream sometimes fails: lod swaps don't settle in 20s

## Play test findings
From playing the game: confirm, reproduce in a test, then fix.

- play test 2026-12-01:
	- npc fireballs fly too fast; tune their projectile speed and cover it with an npc skill test
	- towns have too little grass; check the town population's and biome's grass spawn density
- play test 2026-11-20:
	- cloth sticks to a forearm: part of the shirt follows it (a shirt should move as one piece)
	- the crack overlay is missing in coop (the second player's screen), not reproduced: tst coop_block_crack shows
	  both players' cracks, software and --gpu. Hit by melee or a skill? Near the first player or far? Which build?
	- players can talk to each other, but the second player didn't take part
- The second player flying away, off the minimap, crashed the game (2026-11-19), not reproduced: tst
  coop_map_markers flies them 6000 blocks off (tiny, the whole world, --stress) without a crash. Which build and
  platform, was the map open, flying up or along?
- A crash switching windows (2026-11-19), not reproduced: tst navigator_inventory and coop_navigator switch fast (RB
  and LB) with an item in hand and a tooltip up; no core dump left. How were they switched (keys, mouse, gamepad),
  in split screen? Maybe the gamepad item pick up abort (fixed in a179f4344); coop_respawn_navigator (a death and
  respawn first) doesn't crash either
- 3D huds in XR:
	- the stats panel, actionbar and minimap spawn in the same spot
		- the stats panel: spawn it over your right hand when you look at it for a few seconds, fade it out after
	- the actionbar should stay below your head, so you see it looking down; it didn't follow the player
	- the minimap: remove it in XR for now (the map is there), keep it in the normal game
	- uis sometimes spawn overlapping the taskbar, and not always in front of the camera
	- billboards are rotated: align them to the camera; tests for billboards, polish them
	- tooltips in 3D look wrong
	- last: a 3D mouse option, switched to when the stick moves it

## Game bugs

### Terrain, lods and lighting

- Physics on lower lod chunks used to glitch; check whether it still does
- Seams still flash where lods meet while walking, rarely (doc/plans/chunk_lods.md)
- Grass shows overlapping copies, two lods at once (rare): tst grass_overlap (vodes3/tst) sees no copies at the same
  position yet; compare by block cell next (an offset copy, i.e. another lod's scale)
	- seen only loading a saved realm, not in new games: maybe a race with lod changes
	- the load had broken the tilemap (water) at the time
- A house's inside was mostly bright, loading a game (play test 2026-11-15): half the house fully lit, as if its
  light was worked out before the house was placed, or not again after (seen with light gizmos)
	- light isn't saved, it's rebuilt on load (src/lights/lights3/sys: refresh, sunlight, editing, flood)
	- needs: a real save (zox_tst_save=<realm folder>, from the play machine) and where the house is
	- then a tst load_light: load it, find the enclosed air in the house, compare it to a sealed room's light

### Rendering

- The debug label's font disappears now and then and comes back; maybe its meshes lost while streaming (memory?)
- Cube lines (DebugCubeLines, geometry/lines/lines3): their faces from the block's visible sides, drawn over the
  overlays (depth test off)
- The chunk bounds debug lines are broken

### UI, editor and input

- Release builds carry many debug uis: finish the terminal ui (an input field, log lines, /help) and move the debug
  uis behind it (/testui, gizmos)
- The crosshair flickers its size too fast: smoother animations, one for npcs and one for terrain or air
- The third person camera is buggy: a rework (refactors.md has the orbit), following more naturally behind the
  player, the switch between first and third person without edge cases
- The editor's hierarchy scrollbar is broken, and goes into the header
- Inspector buttons' text goes outside their size: buttons sized to their text, with horizontal scrolling in the
  scroll area when it's wider
- Virtual list: respawned slots (ListVisible changed, i.e. a dock resize) show empty for a frame before they are
  bound; spawn them hidden until their first fill

### Memory and shutdown

- A memory leak in realm generation, while vox models generate (colour spawning): find it with valgrind on x86
- Memory: global startup/teardown allocations are still reported by `build.sh --debug --memory`, including wav, shader,
  font and texture asset data. The game-cycle array, text, queue and model-runner leaks fixed today are in done.md

### Gameplay and physics

- Tentacles pierce through terrain
- Footsteps are hard to hear unless very loud: the balance, turn the music down a little?
- Placing the last block lowers the raised arm before its animation ends
- Body items can go in any slot: check a slot's type before placing (a hand in an arm slot?)
- An item's count goes up before its world item reaches you

### Generation and towns

- Houses float: lower them onto the ground

### XR

- XR on vulkan (--xr --vulkan, openxr/vulkan.c) is untested in a headset: check both eyes draw upright, and the [XR]
  fps log against the gl es build (2026-11-21)
- XR lag, what's left (the frame's start and the hands' timing are fixed, see done.md): needs a headset to confirm;
  if it's still laggy, read the headset's frame timing log ([XR] fps, openxr/render.c)
- XR lean feels 2-3 times larger than real life (on the build that slid the whole body): tst xr_body has it 1:1
  scaled at 72 fps, the body now leans its spine first (xr_lean_angle_max); check again in the headset

### Platforms

- Steam Deck controller (from the old bug list, unchecked since): R3 acts as start, the analogue triggers (RT, LT)
  don't work as buttons
- Window decorations (the SDL window's edge) are missing in windowed mode on the Khadas: test an sdl window and a
  wayland window, maybe compile sdl ourselves
- Web: the debug build is stuck on loading a game (-O0 and verbose logs are too slow in a browser): use
  bsh/web.sh --release --logs meanwhile

### Zixel

- Restore material2 when gpu resources are restored
- The 2D grid is broken
