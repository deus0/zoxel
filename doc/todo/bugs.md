# Bugs
Bugs, failing and flaky tests, and play test findings. New features are in [next.md](next.md), refactors
and optimizations in [refactors.md](refactors.md). Fixed items move to [done.md](done.md), with a line on the
cause and the fix.

**Contents:**
- [Tests](#tests): [Flaky broken tests](#flaky-broken-tests), [Test fixes](#test-fixes), [Game tests to reduce](#game-tests-to-reduce), [Other test failures](#other-test-failures)
- [Play test findings](#play-test-findings)
- [Engine bugs](#engine-bugs)
- [Game bugs](#game-bugs): [XR](#xr), [Platforms](#platforms)

## Tests
Failing and flaky tests. Each: what fails, solo or only under load, what's known.

### Flaky broken tests
Current nightly/release blockers; keep intermittent entries here until a full github run passes.
- block_break_streaming_world (local, software rendering, 2026-12-22, every time): bsh/tst.sh kills it at 200s, before its
  own 300s timeout (600s scaled). It works, slowly: 100 checks in 95s with --gpu --vulkan, its 64 breaks one after the
  other. Its waiting message still says terrain while it breaks blocks. To fix: fewer breaks, its own message
- lod_swap (local, busy machine 2026-12-22, once): it flies for a fixed time, 38 frames saw no lod swap so nothing was
  tested; no holes or dark swaps. Passes 3 of 3 after. To fix: fly until enough swaps are seen, not for a time
- npc_flee_hurt (CI 2026-12-16, once): the hurt npc went 3 to 5 away, not running; the player hadn't settled in 3s
  and it went on. Passes 3 of 3 locally. Read 2026-12-22: likely the land it runs over (a new world each run) and its
  uneven steps. To fix: the step fixed as npc_attacks does, the world seeded
- xr_navigator (CI xr simulator, 2026-12-16, once): the taskbar never opened ([0] of [0] uis), every check after it
  failed. Passes 3 of 3 locally
- particle_glow (CI 2026-12-17, once): 'the particles weren't drawn: [4] and [68] lit pixels'. Passes 4 of 4
  locally, slowed too (tst/ci_fails.md)
- gpu_restore_android (CI android_test, 2026-12-16, once): failed on the emulator, its log isn't in the job's output
- quest play test (scripted, 2026-12-16, unverified): no HUD in the world (no taskbar, stats or action bar); menu
  titles clipped by their panel ("Which", "Come"); the control pipe's `aim right yaw pitch` pitch unreliable.
  The headset dropped off adb before the icon and 7th tab checks
### Test fixes
Failing tests from full runs, worked through slowly; making tests smaller and faster is ongoing too (onboarding
section 7, doc/engine/tests.md). Each: what fails, solo or only under load, what's known.
- terrain_smoke, liquid_smoke and liquids_smoke wait for a real terrain draw; terrain_meshing_view,
  terrain_meshing_depth5 and chunk_mesh_faces stall waiting for viewport terrain draws; glow_views passes (2026-12-12, its stone
  brighter than the room's corner; glow_view passed vacuously: fixed, module_tests.md lights); xr_sim_eyes draws only its clear colour. All reproduce solo on base commit 2dd05d3a6 as well as the
  resource-refactor tree, so they are pre-existing rendering failures, not parallel-load flakes. gpu_light_views also failed
  during the refactor but was fixed by requiring nonzero MaterialGPULink values before creating render-texture materials
- window_resize_frames in the full app (`--unity`): its far edge wobbles 1-5px, the game's ui (maybe a real bug)
- xr stick facing a flat wall directly: the body's own shallow collision bounds can put the near-plane probe in the
  wall even with no stick lead; the original angled staircase wall doesn't. Head-in-wall fading is still not done
  (doc/features/vr.md): decide the body clearance / fade behavior together and give direct penetration and recovery a test
- aesthetic_town, aesthetic_particles: the player spawns after ~80s (far 16), slower since b53bd6fac's light budgets
  (2026-12-12: over 5 minutes on llvmpipe at far 16, 1080p, a loaded machine; a full run frames them small now)
- worlds: tests on the whole game get a random world each run, so some fail only on some worlds; give a test a seed
  (zox_tst_seed in its setup, as vegetation_chunks) where its check needs a kind of land
- making them faster: the biggest test times first, a world of their own or the void where they don't need a player
  (onboarding "Small and fast"), keep the latest times to compare (doc/stats/results.md, by module: done to ui)

### Game tests to reduce
Game flow tests failing in full runs (local or ci), made game tests (`zox_tst_set_game`, out of `tst.sh all`,
`bash bsh/game_tests/run.sh <name>` runs one). Each needs a minimal test of the same check (doc/plans/tests.md,
doc/howto/tests.md), then the bug fixed there; the game test stays a tool, or goes if the minimal one covers it.
- navigator: "Start again didn't resume the game, the pause menu gone". With item_split's pause menu test: its Start
  button pressed by a navigator, the player state back to playing
- walk_bob: "the head turned [37] times in [11.6] steps, more than down and up once each". A body in the void walked
  at a set speed by the test clock (fixed dt), its head's bob counted per step
- coop_homes: "player [2] spawned [1.6] blocks from the closest home's door". The spawn spot picked for a player
  from a town map set by hand (its function, no second player or split screen)
- physics_turn: "by physics it fell behind the mouse [0.195] of [0.640]". A body turned by physics at a fixed dt
  (physics/tst/common.c) against the angle the mouse asks for
- xr_body: "looking about the feet moved [0.048338]"; xr_lean: "the eyes went into the body [5] frames". The xr
  body in the void (zox_tst_void_setup with the xr sim's head), the head turned and leant by hand, feet and eyes
  checked, no menus or game
- split_screen_game (ci, killed at 200s): two players from the menus into a game, "No Mouse Found on player"
  (controllers/sys/game.c) logged. A second player's devices and canvas spawned alone, then its split view checked
- block_crack_light (ci only, llvmpipe): "it never got its crack vox drawn and seen (stage [2])". A crack vox in an
  air chunk lit by hand (vodes3/fun/lights.c), its face lights read, no player or test level
- block_break_player (ci, now and then; local under load once, 2026-12-12): "break [0] still has voxel [44] and GPU
  faces [0] with its terrain settled": the lethal hit's voxel stayed with its block health there. Its steps wait on
  state now (no 0.25s, 1.5s, 5s), the failure logs the chunk's depth, edits and damages queued. A block hit to
  breaking in an air chunk (its health, the chunk's edit and its gpu mesh), no player or game
- feet_planted (ci, now and then): "walking, the feet stayed planted [0.171469]". A body walked at a set speed in the
  void by the test clock, its feet's steps checked
- third_person_inputs (ci, two runs): "touch dragged right turned the view [-0.22] radians right". The orbit
  camera's turn from a drag set by hand, its sign and size, no level or player spawn
- town_view (ci, and some seeds, Test Fixes above): "no town in the player's region". A seed with a town by its
  start (zox_tst_seed), or the town's generation checked on a region set by hand, then its view
- particles_render (ci, once): "the particles weren't drawn: [782] magenta pixels, [782] before". Particles
  spawned in front of a camera in the void, their pixels read, no game or player

### Other test failures

- tst.sh removes /tmp/zoxel_nosaves_<pid> folders whose pid isn't alive: in a sandbox with its own pid namespace
  (codex exec) every other running test's pid looks dead, so a parallel test lost its save folder mid run
  (coop_respawn_navigator, 100 save errors, 2026-11-26)
- Block voxes never spawn on the test level (zox_tst_level_setup: BlocksSpawned stays off, even in the player's
  chunk), so tests of them use a no-player world of their own (doors, door_rays, gravity_cube_vode: the air chunk)
  By design, read 2026-12-22: the test level turns them off (zox_tst_level_vodes, src/vodes/_.c). Left: say so in tests.md
- nodegraph_values is flaky, the same on 999b39131 (2026-12-22, 4 fails of 5): the right click on its start panel opens the
  empty space's menu, so its delete item never comes. The click is inside the panel (logged), which is likely being
  redrawn after the edit before it. To fix: the panel under the pointer at the press, not at the menu a frame on
- end_game_cleanup is flaky (2026-12-12): one run in three "heap grew [15.9mb] in a game, over [8]mb" on 9b861e533 (before
  the node pins), and now and then "+8" entities left, all UI (5 texts, a text, a scrollview, a list: the metric lines
  list them)
  Read 2026-12-22: the wait before each count watches entities buffers and textures, not the heap, so late frees read as
  growth, and only the last two rounds are compared. To fix: compare to the lowest of the rounds, or wait on the heap too
- dark_relight_emitter (lights3/sys/dark.c) is checked inside a chunk (dark_last_step), not across a chunk's edge, where the
  glow stone is the neighbour's
- tables_stream (terrains, headless) stalls in terrains' module build: "a small terrain stream step to settle (gpu
  buffers [0] ...)" (2026-12-12)
- touch_play aborts (flecs: entities created in multithreaded mode), the same on 98e2cb72d (2026-12-13)
- ui3_occlusion: a 3D ui under the ground shows through only inside the crosshair (its empty centre, ~60 pixels).
  Its frame is placed where its ground lookup has no height map ("its ground [-1]" in every run): past the
  fixture's loaded tunks. Next: the fixture's terrain reach, or the frame placed within it

## Play test findings
- sky_clouds failed once in CI (2026-12-18, run 50320927083: no cloud looking up, 0.03% of the band), passed locally
  Read 2026-12-22: its picture is asked for once a cloud has drifted, with no wait for the clouds to be drawn (cloud_field
  waits for the camera's passes). To fix: wait the same way
- doorway_turned failed in CI (2026-12-18, run 50310456383, its module and shard runs both: stuck at x 7.9 before
  the wall at 8) but passed 4 of 4 locally: flaky under CI's load
  Read 2026-12-22: turned 35 degrees it's 1.13 across, over the doorway's 1, so it only passes if the wall's contacts turn
  it square in its 5 seconds, against a facing set again every frame; slow frames likely lose that. To fix: face it only
  till it reaches the wall, or give it time by distance, not seconds
- towns/glow_light (module suite) segfaulted once in CI (2026-12-18, run 50301845324) in getv_LightOctree, before the
  flood's neighbour voxel lock (1dc3b6def); passed 3 of 3 locally since. Watch for it again
From playing the game: confirm, reproduce in a test, then fix. Fixed ones go to done.md.

- play test 2026-12-14 evening (Quest 3, worn):
	- a street lamp is still not scaled right, about half size (being fixed)
	- terrain chunks and block voxes pop in at short distances: fade them in and out (being fixed)
	- lean isn't perfect: sometimes one foot moves instead; any body movement while leaning in real life feels off
	- block voxes leaving (their chunk's lod coarser, unloaded) still pop out: fading them out needs their deletion
	  deferred (the vodes' lifecycle: to decide); a chunk unloaded past terrain_lod_far isn't faded out either (in fog); an npc
	  hidden past terrain_lod_near still pops out (fades back in)
	- post processing still broken on the headset
	- xr height is a setting: it should be automatic, no setting
	- colours: the theme doesn't complement well, needs polish
- play test 2026-12-14 (Quest 3):
	- the 3D pointer stops early sideways (x), so you get stuck in the options window
	- talking to an npc crashed the game: not reproduced; a ray's stale canvas was fixed (9c0eec62b), to confirm
	- RT didn't attack: it should use the selected action
	- fps in play at far 10 63-69 (72 Hz then; 120 Hz now): sim 5.3ms, 3D ui draws ~2.8ms (~20 gl calls an element),
	  chunk draws ~2.8ms: batched ui or chunk draws for a steady rate
	- scripted: `goto` walks straight (stuck on the home's wall with its door shut)
	- to confirm wearing it: clothes (shorts no longer follow the arms, 2a2131aa6), arms resting with the controllers
	  asleep, leaning (both feet), the eyelids (one almond, not two), menus' size in play, slider knobs over their
	  values, a part's tooltip cut at its right edge (likely the world in front of it)
- play test 2026-12-13 (Quest 3, the control pipe):
	- the game's 3D huds (the actionbar, name labels) draw over the lids as they open and close: only the load ui
	  over them? (render order: ask)
	- looking down past ~70 degrees: the view inside the body (arms, chest's gear); in the simulator the eyes stay
	  0.05 out of both at 1.3 rad: to look at on the headset
	- the load ui's bar between "Loading" and the chunks text in 3D, gone in the load's second part
	- no keyboard in VR
	- options: Inputs lists only "Right Touch Joystick": a headset's Inputs has Stick Select instead, to check
	- multiplayer: the start cube passes through the window
	- game menus: the tab between Parts and Questlog is the Actionbar, toggling the hud already shown
	- actionbar: an empty tan bar over its slots, the Punch tooltip always shown, cut off
	- a hand ahead draws the character's arm over the menus; walking into a wall the camera against it
- play test 2026-12-13 (zoxel, F1 then the editor):
	- the hud's stat bars ("soul Lvl 1") draw over the editor menubar's open popup (New > Graph), though the popup's
	  layer is 240 and theirs ~50; the popup is clickable, it just looks covered
	- HUD text shows faintly through editor window bodies; step icons tiny at the graph's fitted zoom (0.5)
- not reproduced, need how (2026-11-19, 11-20): the crack overlay missing in coop; the second player flying off
  the minimap crashed; a crash switching windows (tests coop_block_crack, coop_map_markers, navigator_inventory pass)

## Engine bugs
- `--profile-ids` crashes the game as it reads its arguments (a segfault in the tests' release Vulkan build, 2026-12-22;
  `--profile` and `--profile-ms` are fine): zox_count_ids_begin's wildcard observers, src/_/profile/fun/system_times.c

- A rare crash in the light flood (lights3/sys/flood.c:77, reading a neighbour chunk's voxels): seen once each in
  place_hit and load_lids by two runs (2026-12-14), not in 16 runs since. The flood reads a neighbour's VoxelNode
  without its VoxelNodeLock (meshing, build_grid.c, takes it). Fixed 2026-12-18: the read under the neighbour's
  VoxelNodeLock (flood.c, fetch_neighbors_voxel_locks); move to done.md once a few runs pass without it

## Game bugs
- [realms] a realm generated again (the editor, tests) makes its stats and instruments a second time beside the old ones (skills and items not checked),
  its sun and biomes don't: clear or keep them the same way (tst realm_restart, 2026-12-22)
- [towns] the aesthetic_town tool (readme shots, bsh/tools/view_town.sh) stalls loading at "near loaded 38/153" (far 16,
  vertical 8, seeds 375758414 and 666); the same on 90790d94a, so from earlier work (found 2026-12-22)

### XR

- XR lag, what's left (the frame's start and the hands' timing are fixed, see done.md): needs a headset to confirm;
  if it's still laggy, read the headset's frame timing log ([XR] fps, openxr/render.c)
- multiview: the world moved with the head on the headset (with real tracking); off by default, on by
  `adb shell setprop debug.zoxel.multiview 1`; render and submit poses checked equal, a moving head test to finish

### Platforms

- Steam Deck controller (from the old bug list, unchecked since): R3 acts as start, the analogue triggers (RT, LT)
  don't work as buttons
- Window decorations (the SDL window's edge) are missing in windowed mode on the Khadas: test an sdl window and a
  wayland window, maybe compile sdl ourselves
- Web: the debug build was stuck loading a game because it combined -O0 with unconditional verbose logs. web.sh now
  uses -O1, keeps ordinary debug logs and makes verbose opt-in. Needs browser verification (Emscripten is unavailable
  locally); bsh/devops/web.sh --release --logs remains the known path meanwhile
