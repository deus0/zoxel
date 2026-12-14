# Bugs
Bugs, failing and flaky tests, and play test findings. New features are in [todo.md](todo.md), refactors
and optimizations in [refactors.md](refactors.md). Fixed items move to [done.md](done.md), with a line on the
cause and the fix.

**Contents:**
- [Tests](#tests): [Flaky broken tests](#flaky-broken-tests), [Test fixes](#test-fixes), [Game tests to reduce](#game-tests-to-reduce), [Other test failures](#other-test-failures)
- [Play test findings](#play-test-findings)
- [Engine bugs](#engine-bugs)
- [Game bugs](#game-bugs): [Terrain, lods and lighting](#terrain-lods-and-lighting), [Rendering](#rendering), [UI, editor and input](#ui-editor-and-input), [Memory and shutdown](#memory-and-shutdown), [Gameplay and physics](#gameplay-and-physics), [Generation and towns](#generation-and-towns), [XR](#xr), [Platforms](#platforms)

## Tests
Failing and flaky tests. Each: what fails, solo or only under load, what's known.

### Flaky broken tests
Current nightly/release blockers; keep intermittent entries here until a full github run passes.
No current entries. Keep intermittent entries here until a full GitHub run passes; the fixed terrain-face regression and
its fresh CPU/GPU playtests are recorded in [done.md](done.md).

### Test fixes
Failing tests from full runs, worked through slowly; making tests smaller and faster is ongoing too (onboarding
section 7, doc/engine/tests.md). Each: what fails, solo or only under load, what's known.
- terrain_smoke, liquid_smoke and liquids_smoke wait for a real terrain draw; terrain_meshing_view,
  terrain_meshing_depth5 and chunk_mesh_faces stall waiting for viewport terrain draws; glow_views passes (2026-12-12, its stone
  brighter than the room's corner; glow_view passed vacuously: fixed, module_tests.md lights); xr_sim_eyes draws only its clear colour. All reproduce solo on base commit 2dd05d3a6 as well as the
  resource-refactor tree, so they are pre-existing rendering failures, not parallel-load flakes. gpu_light_views also failed
  during the refactor but was fixed by requiring nonzero MaterialGPULink values before creating render-texture materials
- module tests run by name in the full app (no --module) fail, their fixtures assume a module build: game_states and
  player_spawn_gate crash (game observers on a realm with no Seed, a camera with no RaycastOrigin), tilemap counts the
  game's textures, window_resize_frames' far edge wobbles 1-5px (the game's ui, maybe a real bug). They pass in their
  module builds; CI ran them in the full shards only while 19f419a16's tool field shifted every module into full
  (fixed 945f054f5). Decide: tst.sh runs a module-owned test in its module build by default, or refuses without --module
- xr stick facing a flat wall directly: the body's own shallow collision bounds can put the near-plane probe in the
  wall even with no stick lead; the original angled staircase wall doesn't. Head-in-wall fading is still not done
  (doc/features/vr.md): decide the body clearance / fade behavior together and give direct penetration and recovery a test
- aesthetic_town, aesthetic_particles: the player spawns after ~80s (far 16), slower since b53bd6fac's light budgets
  (2026-12-12: over 5 minutes on llvmpipe at far 16, 1080p, a loaded machine; a full run frames them small now)
- coop_pause: its shared canvas only sometimes takes a low id (logged), a sure way needs flecs: ask first
- worlds: tests on the whole game get a random world each run, so some fail only on some worlds; give a test a seed
  (zox_tst_seed in its setup, as vegetation_chunks) where its check needs a kind of land
- making them faster: the biggest test times first, a world of their own or the void where they don't need a player
  (onboarding "Small and fast"), keep the latest times to compare (doc/stats/results.md, by module: done to ui)

### Game tests to reduce
Game flow tests failing in full runs (local or ci), made game tests (`zox_tst_set_game`, out of `tst.sh all`,
`bash bsh/game_tests/run.sh <name>` runs one). Each needs a minimal test of the same check (doc/plans/tests.md,
doc/howto/tests.md), then the bug fixed there; the game test stays a tool, or goes if the minimal one covers it.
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
- dialogue_aim (ci, now and then): "the view is [2.39] degrees off the npc's head's middle". The view's aim at a
  head from a body and a camera placed by hand, no npc spawning or talking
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
- end_game_cleanup is flaky (2026-12-12): one run in three "heap grew [15.9mb] in a game, over [8]mb" on 9b861e533 (before
  the node pins), and now and then "+8" entities left, all UI (5 texts, a text, a scrollview, a list: the metric lines
  list them)

## Play test findings
From playing the game: confirm, reproduce in a test, then fix.

- play test 2026-12-14 (Quest 3, the control pipe, master 51ab84d15):
	- the ghost body shows while playing dead (faint, particles at the hips), gone once up; the pause fade even
	- fixed: the pause menu behind the home's wall: the window block's frame and glass drawn over it (the "square, a hole"):
	  the player's 3D menus were depth tested against the world, now drawn over it (tst xr_ui_over)
	- fixed: can't walk out of the starting home: at its open door (0.43 away, facing it), the stick moves nothing (the
	  view's lead was held out of the open door's blocks; the stick walked the body's lagging facing into the frame): walked out on the Quest (0373c58bf), LT opened the door on its left ray
	- fps in play 37-50 (sim ~7ms, eyes ~14.8ms): now 63-69 at far 10 (eyes cull by their own view, chunks drawn
	  direct); far 4 holds 72. Left at far 10: sim 5.3ms, 3D ui draws ~2.8ms (two passes, ~20 gl calls an element),
	  chunk draws ~2.8ms: a steady 72 needs batched ui or chunk draws
	- water drawn see-through, the sand under it (31m from the home); walking into it to check on the headset
	- with the controllers asleep (untracked) the arms stretch across the view, long and pink, to where they were
	- scripted: `aim right ui` gets in with the controllers asleep; `near`/`goto` reach 64 blocks; goto walks
	  straight (stuck on the home's wall with its door shut)
- play test 2026-12-13 (Quest 3, driven by the control pipe):
	- fixed: the "Loading" label swept off view for seconds as the camera jumped (followers snap past 8m); the
	  player's own name label over their head (none in first person); music on with the app away (audio paused)
	- the eyelids: two seen, not one (each eye's lids by its viewport, a headset's views are off centre): by view
	  angle now; recorded on the headset (adb screenrecord, 2026-12-14): one almond opening an eye, alike, closing
	  ~0.5s, opening ~0.7s. To confirm wearing it
	- the game's 3D huds (the actionbar, name labels) draw over the lids as they open and close (all 3D uis are drawn
	  over the lids for the "Loading" label): only the load ui over them? (render order: ask)
	- looking down past ~70 degrees: the view inside the body (arms, chest's gear; maybe the controllers lying on
	  the desk, the arms reaching for them). tst xr_look_down checks the chest bone to 1.3 rad, not its gear; the realm's
	  shirt is no deeper than the chest (its front 0.117, the bone's 0.125) and in the simulator the eyes stay 0.05 out
	  of both at 1.3 rad: to look at on the headset, controllers held up (sleeves near the face), the head forward
	- the load ui's bar between "Loading" and the chunks text in 3D, gone in the load's second part
	- the release build (org.zoxel.xr) is "very buggy": what, to list
	- fps on the Quest 3 (72 Hz): the release build 72 in play (sim ~2.7ms, eyes ~5.8ms) and menus; the debug build
	  ~45 in play (sim ~10ms, eyes ~10ms). Loading drops to 8-30 fps (debug)
	- tst xr_lean fails 1/15 at the old scale and the new: the eyes 0.001 within a part's near margin (frame 690)
	- the world was scaled by the character's height over the player's (menus far and small in play): now fixed, a
	  metre a block (doc/design/vr.md); menus' size in play to check on the headset
	- walkthrough, every ui by the pipe (shots were in a scratch folder, retake):
		- the aim ray does nothing: A clicks the stick's selection, RT nothing, no hover in play, no ray drawn
		- fixed on the simulator (2026-12-14, the control pipe on xr_idle_saves): the stick steps Continue, New Game,
		  Multiplayer in order, and the realm window's Name, seed, Randomise, Enter; the realm window shows its whole
		  list (no scrollbar), editing the seed shows all its digits, B while editing only ends the editing; the
		  options' tabs under its title; Continue clear of the header; after B the main menu's selection on the
		  button that left it
		- every 3D window drew at the world's origin since 80b8bfb78 (twins' DisableTransform left them out of the 3D
		  hierarchy too): fixed by 861b0f474, tst window3_placed
		- the selected button's tooltip over the next one: a 3D tooltip's beside its window now (tst tooltip3_beside)
		- no keyboard in VR
		- options: slider knobs over their values: on the simulator the value's glyphs draw over the knob (a layer
		  above it), to check on the headset; Inputs lists only "Right Touch Joystick": a headset's Inputs has Stick
		  Select (the right stick's selection) instead, to check on the headset
		- multiplayer: the start cube passes through the window
		- game menus (Y): tab icons blank circles (fixed: icon prefab's graph drew over clones, tst icon_clone); the
		  tab between Parts and Questlog is the Actionbar, toggling the hud already shown (opens nothing new)
		- game menus, fixed on the simulator (2026-12-14): the tab strip over tall windows' titles (centred 3D windows
		  fit between the taskbar and the action bar, tst window_fit3); the actionbar over their bottoms (it's under
		  the view since 8b4e8eca2, and hidden in the menus); stat and item icons drawn; tooltips beside their windows;
		  B with nothing selected (after a window closed, the map) closes the opened ui, then the menus (tst
		  xr_menu_buttons)
		- game menus: a part's tooltip ("[Thigh] - Slot ...") cut at its right edge: not its fit (tst tooltip_fit3, every
		  glyph inside it; on the simulator it shows whole), likely the world in front of it (3D uis are depth tested,
		  the tooltip sits right of its window, the home's walls under a metre off): check on the headset
		- actionbar: blank slots (fixed, as the tab icons), an empty tan bar over them, the Punch tooltip always shown, cut off
		- a hand ahead draws the character's arm over the menus; walking into a wall the camera against it
		- loading reads "Chunks [0/0]" throughout; its bar ran past its frame: fixed, counting and in its frame on the
		  simulator (tst xr_play checks the count)
		- new players start in their homes (by design, doc/design/starting.md): its door opens by an action; the play
		  test didn't find it (the room dark, walls all round): windows coming, the door to check
	- tst xr_body (the body under the view half a second after) and xr_navigator (flecs abort, slots.DataLink on
	  Poly) failed once each, passed rerun: flaky
- play test 2026-12-13 (the control pipe, zoxel, F1 then the editor):
	- the hud's stat bars ("soul Lvl 1") draw over the editor menubar's open popup (New > Graph), though the popup's
	  layer is 240 and theirs ~50: statbars render after the popup? The popup is clickable, it just looks covered
	- HUD text shows faintly through editor window bodies; step icons tiny at the graph's fitted zoom (0.5)
- play test 2026-12-01:
- play test 2026-11-20:
	- the crack overlay is missing in coop (the second player's screen), not reproduced: tst coop_block_crack shows
	  both players' cracks, software and --gpu. Hit by melee or a skill? Near the first player or far? Which build?
- The second player flying away, off the minimap, crashed the game (2026-11-19), not reproduced: tst
  coop_map_markers flies them 6000 blocks off (tiny, the whole world, --stress) without a crash. Which build and
  platform, was the map open, flying up or along?
- A crash switching windows (2026-11-19), not reproduced: tst navigator_inventory and coop_navigator switch fast (RB
  and LB) with an item in hand and a tooltip up; no core dump left. How were they switched (keys, mouse, gamepad),
  in split screen? Maybe the gamepad item pick up abort (fixed in a179f4344); coop_respawn_navigator (a death and
  respawn first) doesn't crash either

## Engine bugs

- Deferred delete/respawn of a UI window can recycle its entity id and leave the replacement unlinked or undiscoverable.
  Seen while refreshing an open Parts window after removing an arm: the close and respawn calls both ran, but the player had
  no usable replacement link. Parts now reconciles existing pages instead of recreating the window. Add a minimal Flecs
  regression for delete/respawn id reuse, link cleanup and child lookup; the engine-level lifecycle issue remains open.
- Particles fade by the wall clock (fadeout_system) but die by the capped frame delta (DestroyInTime): below ~3 fps they
  fade out before they're drawn (seen 2026-12-12, not changed)

## Game bugs

### Terrain, lods and lighting

- A house's inside was mostly bright, loading a game (play test 2026-11-15): half the house fully lit, as if its
  light was worked out before the house was placed, or not again after (seen with light gizmos)
	- light isn't saved, it's rebuilt on load (src/lights/lights3/sys: refresh, sunlight, editing, flood)
	- needs: a real save (zox_tst_save=<realm folder>, from the play machine) and where the house is
	- then a tst load_light: load it, find the enclosed air in the house, compare it to a sealed room's light

### Rendering

### UI, editor and input


### Memory and shutdown



### Gameplay and physics



### Generation and towns


### XR

- XR on vulkan (--xr --vulkan, openxr/vulkan.c) is untested in a headset: check both eyes draw upright, and the [XR]
  fps log against the gl es build (2026-11-21)
- XR lag, what's left (the frame's start and the hands' timing are fixed, see done.md): needs a headset to confirm;
  if it's still laggy, read the headset's frame timing log ([XR] fps, openxr/render.c)
- XR lean feels 2-3 times larger than real life (on the build that slid the whole body): tst xr_body has it 1:1
  scaled at 72 fps, the body now leans its spine first (xr_lean_angle_max); check again in the headset
- Quest: homes dim inside in daytime, windows let little sky light in

### Platforms

- Steam Deck controller (from the old bug list, unchecked since): R3 acts as start, the analogue triggers (RT, LT)
  don't work as buttons
- Window decorations (the SDL window's edge) are missing in windowed mode on the Khadas: test an sdl window and a
  wayland window, maybe compile sdl ourselves
- Web: the debug build was stuck loading a game because it combined -O0 with unconditional verbose logs. web.sh now
  uses -O1, keeps ordinary debug logs and makes verbose opt-in. Needs browser verification (Emscripten is unavailable
  locally); bsh/web.sh --release --logs remains the known path meanwhile
- dark_relight_emitter (lights3/sys/dark.c) has no test that fails without it: glow_relight's covered tunnel keeps
  blocks' light whether it runs or not (the sun's dark floods the sky's channel). A case where a dark crosses a glow
  stone's block light is needed (dark_last_step covers dark_flood_light's last step only); module_tests.md terrains
- tables_stream (terrains, headless) stalls in terrains' module build at master 68e914d3a + these commits: "a small
  terrain stream step to settle (gpu buffers [0] ...)"; not touched here (2026-12-12)

- tst player_spawn_gate segfaults (after "Canvas is missing for Player"), touch_play aborts (flecs: entities created
  in multithreaded mode); both the same on 98e2cb72d, before the texture blueprints (2026-12-13)
- ui3_occlusion: a 3D ui under the ground shows through only inside the crosshair (its empty centre, ~60 pixels),
  the old code the same once its frames are drawn (it shot before). Not a 2D depth write (render_ui.c draws with depth
  mask 0), not the crosshair (hidden, the square stays). Its frame is placed where its ground lookup has no height
  map ("its ground [-1]" in every run, old too): past the fixture's loaded tunks, where far terrain is a low LOD or
  missing; 12 blocks deeper it still shows. Next: the fixture's terrain reach, or the frame placed within it.
  The test's frame is blue now, the crosshair red on a block counted before

## Quest playtest 2026-12-14

- the 3D pointer stops early sideways (x), so you get stuck in the options window
- can't walk through a doorway
- talking to an npc crashed the game
- RT didn't attack: it should use the selected action
- no way to open the game menu: a left controller button should
- end_game_cleanup: one entity left after ending a game (fails on master)
- clothes skinning: shorts following the arms reproduced at Block Res 6 (VR's, tst clothes_vr): the forearms hang
  against the shorts there, and 388 shorts vertices kept the forearm's bone (50 voxels off with the arms up). Fixed by
  clothes taking only the parts they cover (2a2131aa6); clothes and clothes_vr now check every clothes vertex's bones
  and pose the body (arms up, out, a stride, sitting...) at both arm lengths. Confirm on the Quest
