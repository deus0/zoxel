# Tests

Zoxel tests run the real game: a test boots it, waits for the world to be ready, checks it, and exits.

```bash
bash bsh/tst.sh list                     # every test
bash bsh/tests/core.sh                   # build and run only Core and Flecs (Linux)
bash bsh/lint/base.sh                    # pure base-library tests: standard C, no ECS or game
bash bsh/tst.sh player_spawn             # build debug, run one
bash bsh/tst.sh all                       # parallel shards, one per two cores (zox_tst_jobs=<n>), before every commit
zox_tst_jobs=8 bash bsh/tst.sh all        # override the worker count; timing guards scale with parallel load
zox_tst_jobs=1 bash bsh/tst.sh all        # run serially
bash bsh/tst.sh stream_npcs --repeat 5   # intermittent bugs
bash bsh/tst.sh <name> --gdb             # a backtrace on a crash
bash bsh/tst.sh <name> --nobuild         # rerun without building
bash bsh/tst.sh vulkan_clear --vulkan    # the vulkan build (tst/bin/tst_vulkan), on lavapipe, --release: tst/bin/tst_release_vulkan
bash bsh/tst.sh all --vulkan-suite       # the tests on both backends (zox_tst_set_vulkan) on the vulkan build
```

As many runs go at once as the machine has room for, whatever the worktree: `bsh/tst.sh` waits by itself, first come first
served, while the processor's over 75% busy or under 2GB of memory is free, a build's or a played game's use counted
(`bsh/tests/slot.sh`). One can always run. At most half the processor's threads, `zox_tst_slots=<n>` sets another most.
The whole suite and `perf_` tests wait for the others and run alone, so nothing runs beside a measurement. One run at a time in a worktree, its builds share a folder.

- `zox_tst_dir=<dir>`: tst.sh writes logs and test files there instead of `tst/`, and builds to `tst/bin/tst_<dir>/`
  instead of `bin/zoxel_*_dev/` (`zox_tst_out=<name>` names that build), i.e. to keep two runs in one checkout from
  rebuilding each other's binary.

- Exit code 0 is a pass. A failed run's log is kept: `tst/<name>_failed_*.log`.
- `bash bsh/tst.sh all --shard 2/8` runs the second of eight even parts (by the times in [tests.md](../stats/tests.md)),
  `--skip <name>` leaves one out. `--engine-suite` and `--game-suite` are its two halves: src/'s tests, and gam/<game>/'s own. `all` writes each result to `tst/results.tsv`: name, seconds, PASSED or FAILED,
  and why a failure failed (its timeout or stall, else its first error, else how it was killed).
- `bash bsh/tst.sh lint_builds` checks compilation and linking. On Windows it checks OpenGL and Vulkan.
  On Linux it checks headless, OpenGL, and Vulkan for each available Linux architecture, plus Windows
  through MinGW when installed. The Linux runner reports when Vulkan headers are missing. It also checks `make run`'s
  build (`--logs --timings`) and that the flecs patches apply, its first step. Run it before every push: the test
  run skips it.
- `bash bsh/build.sh zoxel --check --vulkan --out lint_local` uses the release defines with optimization
  and link-time optimization disabled. It links an executable without staging runtime files.
- Tests run hidden (`--background`), silent, with software rendering, capped memory and a timeout.
- tst.sh builds `--debug --logs`. Testing a `--profiler` build with `--nobuild` adds merges (pipeline_syncs fails on it)
- Tests run on `--tiny` terrain, ones in `medium_tests` (bsh/tst.sh) on `--medium` (far lods to compare), ones in
  The on-demand [town screenshots](tools.md#town-screenshots) use far and tall terrain (--vertical 8),
  little fog, 1080p, and seed 375758414. The [particle GIF](tools.md#particle-gif) shares the
  capture settings and defaults to tiny terrain. Both captures are excluded from `tst.sh all`.
- Tests render in software (mesa llvmpipe, offscreen). The egl device is picked by machine: 0 on x86, 2 on the
  arm board. Override it with `zox_tst_egl_device=<n>` ("Invalid EGL device is requested" means a wrong one).
- Tests use their own settings (defaults, i.e. Block Res 4). To run like real play, copy real ones in:
  `zox_tst_settings=$HOME/.config/zoxel/settings.cfg bash bsh/tst.sh clothes` (a finer Block Res doubles every model).
  Load tests also take `zox_tst_save=<realm folder>`, a copy of a real save.
- Web tests (`bash bsh/tests/web_tst.sh [names]`, [DevOps](devops.md)) run in headless chromium, swiftshader's webgl, with
  `--tst-timescale 2`. `zox_web_tst_cpu=<n>` slows the page's cpu n times, as ci or a slow machine:
  `zox_web_tst_cpu=8 bash bsh/tests/web_tst.sh --nobuild player_spawn` (8 is slower than ci). `zox_web_tst_args` and
  `zox_web_tst_timeout` (180s) change the game's args and the browser's limit.
- Android tests (`bash bsh/android/tst.sh`, [Android](android.md#smoke-tests)) run the native `render_smoke` and
  `terrain_smoke` on an adb device, then minimize and restore the app. CI uses an x86_64 emulator; Waydroid and phones
  work locally.
- `make run` is the release build, tests the dev one: a release-only bug needs the release binary (`make prerelease`).
- The harness is [src/_/tst/_.c](../../src/_/tst/_.c), the runner [bsh/tst.sh](../../bsh/tst.sh).

## Timing-sensitive tests

**Tests are minimal and deterministic, and go by events, not time** (2026-12-25). In this order:

1. Call the function, or run the system itself (`zox_run(world, zox_id(name))`), and check at once: no frame in between
   (`tst portal_link` `portal_save` `portal_skill`, each whole in one frame).
2. What moves by time is run at set times: `zox_tst_animation_run_at` for a tween, `zox_delta_time` set round a system's run,
   the fixed clock for physics (`zox_tst_clock_prepare`, `tst portal_traverse`).
3. What another thread or the gpu does is waited on by its event: the shader linked, the chunk made, the tag gone. No limit
   of its own beside it: the test's timeout is the limit, `zox_tst_waiting` says on what.

A test that passes alone and fails in a full run waits on time, not on what it needs. Reproduce it under load first:
`for i in 1 2 3 4 5 6; do bash bsh/tst.sh <name> & done; wait` (6 copies at once). Then:

- **Wait on the condition, not frames or seconds**: the mesh drawn, the chunk loaded, the click taken, the clock's time.
  A frame count or a timer that's enough alone runs out on a loaded machine (`tst realm_pause` waits on the camera's
  blur eased back, not 1s; `tst block_break_player` on the block's health, not 1.5s a break).
- **Progress on the condition too**: `zox_tst_progress(value)` with what the test is waiting for (chunks loaded,
  a life counting down, calls made). Its stall check fails a test whose value hasn't changed for
  `zox_tst_stall_seconds` and says what it waited on (`zox_tst_waiting`); a frame count as progress never stalls,
  it only times out.
- **Settled, not first seen**: judge terrain once it has stopped changing for a few frames (`tst terrain_playtest`,
  `tst town_light`), not on its first frames while chunks still swap detail.
- **Its own things**: parallel copies share nothing but the machine; a test that finds things by a fixed id or the
  first row can find another's (`tst network_join_game`: each room's id is its port).
- **A flaky test is redone, not rerun** (2026-12-23): minimal, and the same answer every run. A function or an event called
  directly, plain values or a few entities, a fixed step and seed. A rerun only unblocks today.
- **Simulated input a step at a time**: only where input is what's tested. Set the device, run the system that reads it,
  check at once (`tst input_bindings`). A press left for some later frame can land on a redraw and be lost: elsewhere
  click by the event itself, `on_element_clicked` (`tst nodegraph_values`).
- **The smallest fixture**: a test that boots a game to check two doors waits on the whole game under load
  (`tst door_rays` now runs on the air chunk, 110s to 1.3s).
- **Prove it**: break the behaviour, see it fail with a message that says why, restore. Then 6 copies x 2 rounds.

## Writing one

A test is two functions in a module's `tst/` folder, registered in the module's import:

```c
// tst: my_thing, what it checks, in a line or a few
//  - run: bash bsh/tst.sh my_thing
byte zox_tst_my_thing_ready(ecs* world) {
    // called every frame: return 1 once the world is ready to check
    zox_tst_waiting = "the player's character";     // logged if it times out
    return zox_valid(dbg_player);
}

void zox_tst_my_thing_check(ecs* world) {
    zox_tst_check(1 + 1 == 2, "maths broke, got [%i]", 1 + 1);
}

void zox_tsts_my_module() {
    zox_tst_add("my_thing", zox_tst_my_thing_ready, zox_tst_my_thing_check, 30);
}
```

- **In game by default**: tests start with `--autostart`, straight into a new game.
- **Setups** run once every launch argument is read (`--background` among them), before boot
  (`zox_tst_setup_selected`, from main and module_main): a setup that boots something, i.e. the renderer fixture,
  sees the test's arguments.
- **The renderer fixture** (`src/rendering/tst/fixture.c`): a module build boots no app; an app test that needs only a
  gpu context sets `zox_tst_set_setup(name, zox_tst_renderer_setup_or(NULL), 1)` and runs in its module's own
  rendered build (`verified_modules` in bsh/tst.sh), spawning its own camera, mesh or texture; ui's canvas fixture
  builds on it.
- **Menus**: `zox_tst_set_setup(name, NULL, 1)` runs through the main menu instead (no game).
  Pure logic tests (composing, octrees, mixing) use it too, they're quicker.
- **The void**: `zox_tst_set_setup(name, zox_tst_void_setup, 1)`: the player's character alone, no game or terrain
  (src/controllers/tst/void_player.c). From the main menu a realm of its own (its body parts and items) and the
  player's character far past the menu's scene, kept there by its tags (`DisableGravity`, no `InsideBlock` or
  raycast), its camera on its head in first person, the player set playing; `zox_tst_player_spawn_ready` and
  `zox_tst_player_character` work as in a game. For tests of the body, its poses and what it holds, isolated from
  streaming and physics, and without the terrain's wait: `held_view` `guard_pitch` `free_roam_pose`
  (more to move: next.md, Tests).
- **Exits**: `zox_tst_set_exits(name)` passes when the app closes itself (exit buttons).
- **Two processes**: a test in tst.sh's `paired_tests` runs with `<name>_client` beside it, a second game with its own
  log (`tst/<name>_client.log`); both must pass, and `all` doesn't run the client alone. They meet on a net port of
  their own (`--net-port`, `zox_tst_net_port`, 23460), not a game hosting on the machine. `network_pair`: one hosts in
  a game, the other joins from the menus, each sees the other's body move.

## Patterns

- **Stages**: a test that does several things keeps a stage and its frames, one step per stage
  (`tst resume_no_punch`, `tst quest_dialogue`). Wait a few frames after a change: commands are deferred.
- **Deterministic**: if what you need is random (a quest giver nearby), make it, don't wait for it
  (`tst quest_dialogue` makes an npc a quest giver).
- **The fake mouse**: [src/ui/tst/helpers.c](../../src/ui/tst/helpers.c), `zox_tst_mouse(position, pressed)`,
  `zox_tst_find_click`, `zox_tst_ui_pointer_position`. Press and release on different frames.
  `zox_tst_mouse_taken(position, pressed)` waits until the pointer is there and its button state has been through the
  click systems (this frame and the last), in place of holding the mouse a count of frames.
- **The fake keyboard**: tests read no real keyboard (`zox_keyboard_fake`, on for every `--tst`). Find a key child with
  `keyboard_get_key(world, keyboard, zox_key_w)` and hold or release its `ZeviceButton` with `keyboard_set_key`; the state
  stays until changed (`tst keyboard_events`). Before, SDL overwrote the monolithic keyboard state each frame and tests pushed velocity.
- **Listening**: tests run silent. A test can turn sounds on (`nosounds = 0`) to check sounds spawn, nothing
  plays. To hear one: `--sounds`, to record one: `SDL_AUDIO_DRIVER=disk` (see [audio.md](../modules/audio.md)).
- **Files to look at**: write a screenshot with `zox_tst_path("look.png")`: it goes in its module's and
  test's folder, `tst/<module>/<test>/look.png` (a game test's module is its folder in gam/<game>/tst/, as
  `tst/models/editor_playtest/`: `zox_tst_folder`); a name with a folder goes in its module's
  (`zox_tst_path("walk_views/walk.gif")`: `tst/parts/walk_views/walk.gif`), making the folders; its logs beside them, `tst/<folder>/<test>/<test>.log` (failed ones `<test>_failed_<time>.log`);
  never a hardcoded path: the game runs from `bin/<build>/`, tst.sh passes the folder. A screenshot's format is its
  extension: `.bmp` for tests to read back (`zox_load_bmp`), `.png` to open (graphics/fun/screenshot.c, bmp.c, png.c).
- **A screenshot of a game**: `bash bsh/tool.sh screenshot` (`tst/controllers/screenshot/<flags>_<time>.png`, each run its own),
  `--xr-sim` for the XR simulator's two eyes side by side (a 1440x720 window, each eye square), `--bmp` for a bmp. A
  capture tool, not a visual regression test, so `bash bsh/tst.sh all` leaves it out ([tools](tools.md#screenshots)).
- **Looking at a held block in first person**: `bash bsh/tst.sh held_view`, then `tst/held_view/` (down, level,
  up): a plain block held, in the void, checked in view, on the palm's side of the hand, clear of the view's middle
  and upright (src/actions/tst/held_view.c).
- **Looking at a character**: `bash bsh/tools/body.sh` (your settings, i.e. Block Res 5), then `tst/body_views/body_views.png`: a
  dressed character in the void from 4 viewports (src/equipment/tst/body_views.c).
- **A video of any test**: `bash bsh/tst.sh <name> --record` leaves `out/tests/<name>_<date>_<time>.mp4`, the last 10 kept
  (bsh/tests/record.sh). The runner starts and stops it, a test has nothing to do; without the option nothing is recorded.
  60 frames a second (`zox_tst_record_fps=30` for fewer) of the test's own clock: smooth however slow the machine if it steps it
  (`zox_tst_step(1.0 / 60)`), else as fast as it ran. The window's size, `--1080p` for a bigger one. From the test's first
  frame, loading too, or once its fixture's made if it has one. A test with no graphics says so and passes as ever; one
  that makes its own gifs (walk_views, punch_views, lod_flyby) keeps to those. ffmpeg makes the video: not installed,
  tst.sh asks to install it before it starts (bsh/shared/install_lib.sh `zox_require_command`, by the system's package
  manager, winget first on Windows). Without it the recording stays a gif, of 30.
- **A scene of its own**: `zox_tst_set_fixture(name, fixture)`: the app boots with no menu or game, the fixture is called
  each frame till it returns 1, then the test runs (src/parts/equipment/tst/handling_views.c, a character in the void).
- **Looking at an animation**: `zox_gif_record(path, fps)` records the screen from the next frame, `zox_gif_stop()`
  finishes it (src/graphics/fun/gif.c, each frame its own 256 colours, held for the real time between frames). i.e.
  `bash bsh/tools/punch.sh`: the punch from 4 angles, `tst/punch_views/punch.gif`, `punch_slow.gif` (2s) and
  `tst/punch_views.png` (its frames in a grid); `zox_tst_gif_fps=30` for more frames (20 by default).
  `bash bsh/tools/walk.sh`: the walk from 4 angles, `tst/walk_views/walk.gif`, crouched `crouch.gif`, and `tst/walk_views.png`.
- **Looking for a flicker**: a screenshot is one frame, and a flash can last one or two. `zox_frames_record(count)`
  records every frame in memory, from the end of the frame it's armed in, so arm it a frame before the change.
  `zox_frames_flash(settled, strayed)` then finds pixels the first and last frames agree on that a frame between
  strays from, whatever their colour; `zox_frames_save(prefix)` writes them as pngs (src/graphics/fun/frames.c). i.e.
  id_window's opening, where a render camera drew grey onto the screen (src/stats/tst/id_window.c). A flash that isn't
  white reads as whatever its colour is in the frame: look for change, not a colour.
  `--bones` on any of these draws the bones over the body made see through and painted by bone.
- **Looking at a model**: `bash bsh/tools/model.sh <name>` (iterating a blueprint: edit, run, look at
  `tst/models/<name>.png`, ~45s with the build, ~10s `--nobuild`), or `zox_tst_model=<name> bash bsh/tst.sh model_views`, then `tst/model_views.bmp` (kept per model in `tst/models/<name>.bmp`): a realm
  model from 4 viewports on gray (`spawn_viewport_camera`, `CameraFilter`, see [src/models/tst/model_views.c](../../src/models/tst/model_views.c)).
  `zox_tst_model_variants=1` shows a model group's first 4 variants side by side instead (i.e. `zox_tst_model=chook`).

- **Fixtures by module** (a module build boots only what its module has): `zox_tst_set_setup(name, NULL, 1)` a
  headless test with no app; `zox_tst_renderer_set_app` an app test needing only a gpu context
  (rendering/tst/fixture.c); `zox_tst_ui_set_app` one on a canvas (ui/tst/fixtures.c); `zox_tst_huds_set_app` one on
  the game's menus (huds/tst/fixture.c); `zox_tst_set_full` one only the full game can run, kept in its shards;
  `zox_tst_set_vulkan` one run on vulkan too (`--vulkan-suite`, CI's last engine shard: gpu_restore, gpu_restore_game);
  `zox_tst_air_chunk` one empty chunk, `zox_tst_world_ready` a world with no player, `zox_tst_player_spawn_ready` a
  spawned player (controllers/tst/_.c). `zox_tst_views_only` hides the hud and the menu camera's view for a test's
  own viewports. Pick the lowest that has what the test checks.
- **Chunk lighting**: [src/terrains/voxel/tst/light_helpers.c](../../src/terrains/voxel/tst/light_helpers.c), with the
  room helpers in glow_relight.c: a block's light by channel (`zox_tst_light_at`), a hollow box written as an edit or
  as generation writes (`zox_tst_box_write`), its walls' and inside's light (`zox_tst_box_lights`), a chunk's light
  stage (`zox_tst_chunk_light_stage`), each drawn face with its corner lights, gpu or cpu (`zox_tst_chunk_mesh_faces`),
  and the most light a face may have (`zox_tst_face_light_bound`). Start from the air chunk fixture (air_chunk.c), as
  tst generated_dark does.

## Test the engine, not the content

Engine features get tests; content made from them doesn't. A node graph is content: test each node and the node
systems that run graphs (`model_nodes`, `node_graphs`), not each block's or model's graph built from them. A new block
(a pot plant) is data from tested nodes: look at it with the block viewer (Looking at blocks and models), don't pin
its shape in a test.

## Kinds of tests

| Kind | It | Made by | Run by |
|---|---|---|---|
| test | checks one thing, small, on its own | `zox_tst_add` | every suite, CI: `bash bsh/tst.sh all` |
| game test | plays the game as a player would, checks a flow through it | `zox_tst_set_game` | `bash bsh/game_tests/run.sh` |
| manual test | checks, but long or broad: run by hand while working on what it covers | `zox_tst_set_manual` | `bash bsh/tst.sh <name>`, in no suite |
| stress test | checks under a big load | `zox_tst_set_stress` | `bash bsh/tst.sh stress` |
| perf test | measures, its numbers kept | `zox_tst_set_perf` | `bash bsh/tests/perf.sh` |
| tool | checks nothing, makes a picture or a recording to look at | `zox_tst_set_tool` | `bash bsh/tool.sh <name>`, in no suite |

## Manual tests

A manual test is run by hand while working on what it covers. It passes or fails like any test, but it's too long or too
broad for every run: it goes through many cases to find where something breaks. No suite or CI runs it.

- Make one with `zox_tst_set_manual(name)` after `zox_tst_add`; it's listed as `[tst] manual: <name>`
- Run it by name, `bash bsh/tst.sh <name>` (`--module <module>` builds only its module); a script that runs a few and prints a table goes in `bsh/tests`
- **CI is to take under 10 minutes** (2026-12-25), to fit Codeberg's runners ([devops](devops.md)): a test that takes 10 seconds or more
  is manual, or it stalls every run. Its time is in its log, from `running [<name>]` to `PASSED`; what it covers keeps a short
  test in the suite where one can
- Nothing random: go through every combination in a fixed order, so a change in its numbers comes from the code
- One test a view or mode (`camera_walk`, `camera_walk_third`, `camera_walk_hitch`), so each runs on its own or side by side
- A new test is always manual first. Once it's proved useful it moves to the automatic ones: take its `zox_tst_set_manual`
  line out, and its row below
- Too long to move as it is, what it finds gets a small test in the regular suite, that one case alone (`camera_walk` found the turn between two
  walls, `tight_gap` keeps it fixed)
- With nothing it checks it's a tool; playing a flow of the game through, it's a game test

| Manual test | Goes through | Checks | Run |
|---|---|---|---|
| `vox_size` | a vox model at every depth, 1 to 7 | as big at each, filled to its bounds, no gap under it | `bash bsh/tst.sh vox_size` |
| `trail_stack` | uis of 4 heights over one head, one gone, one resized, then its owner dead | none overlap, in their order, the rest close up; the dead's stay put | `bash bsh/tst.sh trail_stack` |
| `dialogue_choices` | a dialogue's line with two choices, a gamepad on Next | the pad's on the first choice, back on Next once they go | `bash bsh/tst.sh dialogue_choices` |
| `chest_taken` | a chest's item taken into a saved slot, then one without an ID | the character saves and comes back with it; one it can't name is left out, the rest saved | `bash bsh/tst.sh chest_taken` |
| `burn_death` | a character burnt to death, killed by a hit, by its first, and deleted in its fight | its health bar and other uis fade out, none come after | `bash bsh/tst.sh burn_death` |
| `skeleton_run_stop` | a bare skeleton's run slowed to a walk, then to a stop | its head eases back from the run's lean, a first person view on it | `bash bsh/tst.sh skeleton_run_stop` |
| `locomotion` | five bare skeletons (a person, short, long, crouched, four legs) walked, run, stopped and turned through a course, at 60, 30, 15 and 12 frames a second | the foot stood on does not slide, planted ones stay on the ground, steps take turns, it leans with its speed and stands upright | `bash bsh/tst.sh locomotion` |
| `feet_planted` | one bare skeleton standing, its spine leant, shifted slowly sideways, the same without `PlantFeet` | planted feet stay, step one at a time and settle under it; not planted they slide | `bash bsh/tst.sh feet_planted` |
| `turn_about` | a vector turned about an axis, the angle back, a number wrapped | `float3_turn_about`, `float3_angle_about` and `float_wrap` agree | `bash bsh/tst.sh turn_about` |
| `locomotion_shoved` | the same shoved, thrown up, limp, near to far and back, a foot on a step, one with no legs | the feet let go and held as they should, back on the ground under it after | `bash bsh/tst.sh locomotion_shoved` |
| `maths_obb_touching` | turned boxes apart, touching and overlapping | the points they touch at, the way out and how far | `bash bsh/tst.sh maths_obb_touching --module maths` |
| `loose_bodies` | loose boxes dropped, stacked, walked into, light to too heavy | they lie still, stay stacked, go by their mass, none inside another | `bash bsh/tst.sh loose_bodies --module physics` |
| `loose_grips` | a loose box held, dragged and let go as it moves | the grip holds no harder than its strength, pulls back as much, keeps its speed let go | `bash bsh/tst.sh loose_grips --module physics` |
| `handling_reach` | a bare body's hands to things at many heights and sides | they touch it, under half a second, not through it | `bash bsh/tst.sh handling_reach --module bones` |
| `handling_hold` | boxes of several sizes and weights picked up, walked, turned, knocked and let go | the palms stay on, it comes back after the knock, it keeps its speed let go | `bash bsh/tst.sh handling_hold --module bones` |
| `handling_push` | boxes from light to too heavy, pushed then dragged | the heavier the less it goes, too heavy stays and stops the body too, never inside it | `bash bsh/tst.sh handling_push --module bones` |
| `handling_brace` | a bare body shoved at a wall or a crate, with arms and without | its hands hold it up better than the wall alone, never through it, off again once steady | `bash bsh/tst.sh handling_brace --module bones` |
| `handling_limbs` | six bodies with 0, 1, 2 and 4 arms, four legs, no legs | each holds with what it has and stays up | `bash bsh/tst.sh handling_limbs --module bones` |
| `handling_world` | a villager on bricks, shoved at a brick wall, then given a crate | its hands on the wall's face, the crate carried and put down | `bash bsh/tst.sh handling_world` (`--record` to watch) |
| `capsule_carry` | a capsule body by a pebble, a boulder and a heavy box on flat ground | the first two picked up, carried and put down, the heavy one stays; the quick one to run while working on it | `bash bsh/tst.sh capsule_carry --module bones` |
| `zeland_rocks` | zeland's character by a pebble, a boulder and a heavy rock, the action button pressed | the first two carried and put down, the heavy one stays, none creeps down its slope | `zox_tst_game=zeland bash bsh/tst.sh zeland_rocks` (`--record` to watch) |
| `rock_shape` | rocks of 30 seeds | they fill their box, are closed, the same each time | `bash bsh/tst.sh rock_shape` |
| `handling_views` | a whole character carries a crate, then pushes a heavy one | held off the floor, carried, back on it, the heavy one moved | `bash bsh/tst.sh handling_views` (`--record` to watch) |
| `balance_shoved` | six bare bodies (short, long, crouched, four legs, none) hit, hit twice, pushed and shoved hard, from 8 sides or 4, slow frames too | a hit makes them stumble, a hard shove fall, all steady and upright after, no pose jumps | `bash bsh/tst.sh balance_shoved` |
| `balance_steady` | five bare bodies walked, run, stopped and turned, one looking at a point, at 60, 30 and 15 frames a second | never off balance by their own move, the head level, its look on its target through a hit | `bash bsh/tst.sh balance_steady` |
| `balance_held` | a bare body into a wall, pinned as it gets up, killed and gone far as it lies, seen from, put somewhere else as it stumbles | it stops or stumbles, tries again, is let go, never falls seen from | `bash bsh/tst.sh balance_held` |
| `balance_fall` | a villager on a brick floor, hit, then shoved hard | it stumbles, then falls, lies on the floor and gets up with its movement back | `bash bsh/tst.sh balance_fall` |
| `fall_view` | the level's first person player shoved off its feet | its view goes over and back up with it, no snap, never in the ground, as it was after | `bash bsh/tst.sh fall_view` |
| `xr_fall` | a headset's player shoved off its feet, on the simulator | only its body goes over: the view never turns, sinks or jumps, no ghost | `bash bsh/tst.sh xr_fall` |
| `zoxball_throw` | a zoxball thrown at a creature, each stage's picture | it's held, flies, shakes and catches | `bash bsh/tst.sh zoxball_throw` |
| `pals_journey` | pals caught, summoned, followed by, fought with, stored, their game left and continued twice | they're the same after, in their slots | `bash bsh/tst.sh pals_journey` |
| `pals_window` | the pals window and viewer, clicked through | a pal's in one slot, stays where it's put, the viewer's button lit while it's open | `bash bsh/tst.sh pals_window` |
| `pal_bar` | a pal thrown from the action bar, beamed in, thrown at a foe | it's out where the ball lands, back in its slot | `bash bsh/tst.sh pal_bar` |
| `camera_walk` `camera_walk_third` `camera_walk_hitch` (a 50ms frame every 37th) | standing and 8 directions, by walking, running, jumping, crouching and punching, by looking left, ahead and right, among bumps and walls, over chunks' edges | the view never snaps, a first person one never jumps on its body | `bash bsh/tests/camera_walk.sh [60 240]` (frames a second): both, a table and every frame in a csv |
| `portal_walk` | the skill's portals in the game: shot, seen through, walked and fallen through, by a villager too, the realm left with them open | it comes out where and as it should, only two at once, nothing left on the gpu | `bash bsh/tst.sh portal_walk --unity`, then its pictures |
| `portal_town` | the first city's portal house, to the other town and back | the pair opens, its land's there, it stands on that floor, the scouts go | `zox_tst_seed=6 bash bsh/tst.sh portal_town --unity`, a few seeds: each world's towns differ |
| `portal_far` | a pair twenty chunks apart | the land there comes before the player, what it left goes | `bash bsh/tst.sh portal_far --unity` |
| `portal_saves` | two portals, the game left and continued | the same two on their walls, linked, walked through | `bash bsh/tst.sh portal_saves --unity` |
| `portal_layered` | a portal on a wall, a camera moving round it at the middle of the world, 500 and 2000 metres out | none of the wall shows through | `bash bsh/tst.sh portal_layered --module portals` (`--vulkan`) |
| `ui3_layered` | the same with a 3D ui half a centimetre off, as a sign's words are | none of the wall shows through | `bash bsh/tst.sh ui3_layered --unity` (`--vulkan`) |
| `xr_portals` | a pair seen in the simulator's two eyes, turned, aside, far out, in each other, See Through Portals off and on | each eye's picture is what it'd see there, not the other's | `bash bsh/tst.sh xr_portals --unity` (`--vulkan`, `--multiview`) |
| `xr_portal_walk` | a headset's body through a portal by the stick, a lean in and back, a drop into a floor's | the eyes come out where they went in, turned with it, at the same speed, the lids open | `bash bsh/tst.sh xr_portal_walk --unity` |
| `portal_dispose` | portals seen, then destroyed, shut, their terrain or camera gone, See Through Portals off | textures and buffers back to what they were | `bash bsh/tst.sh portal_dispose --module portals` |
| `player_game_saves` `player_game_saves_npcs` `player_save_lost` `journal_failed` `split_screen` `exit_game` `end_game_cleanup` | whole games: saved and continued, a journal that can't be written, two players, a game left, four begun and ended | what was saved comes back, the screens split, nothing left behind | `bash bsh/tests/game_flows.sh`, before a push |

## Game tests

A game test plays the game as a player would: a whole game, input, a flow through several modules (right click an
npc, talk it through). They're slow and broad, so they're kept out of `bash bsh/tst.sh all` and pre release runs:

- `zox_tst_set_game(name)` after `zox_tst_add` makes one; it's listed as `[tst] game: <name>`, not `[tst] test:`
- a capture with no check is a tool, not a test: `zox_tst_set_tool(name)`, `[tst] tool: <name>`, in no suite, run
  by name (bsh/tool.sh, doc/howto/tests.md)
- non-gameplay tests suppress the app's start-scene vox before boot, so it cannot contaminate visual comparisons; game
  tests and ordinary startup keep it. The decision uses stable test metadata, not the transient test-name string
- `bash bsh/game_tests/run.sh` runs them all, `run.sh list` lists them, `run.sh <name> [tst.sh options]` runs one
- the logic under each keeps its own small tests in the regular suite (a game test finds a bug, a small test pins it)
- examples: `npc_talk` and the procedural `stream_seams_world` soak; the broader `lakes`,
  `town_furniture`, `menu_flow`, `npcs_after_load`, `navigator_inventory`, `coop_navigator` and
  `coop_respawn_navigator` scenarios; `run.sh list` is the current list

## When you fix a bug

Add a test that would have caught it, small: when the bug is in one function, call it on data set by hand
([howto/tests.md](../howto/tests.md)). Then **check it does**: put the bug back, run the test, see it fail.
(`tst node_graphs` fails with the old exclusive `NodeLink`.)

## The tests

| Area | Tests |
|---|---|
| Lints (scripts, no game) | `lint_systems`: system names, signatures, timers (bsh/lint/systems.sh) `lint_maps`: the maps tool on dumps made by hand (bsh/lint/maps.c) `lint_style`: no new raw `ecs_` calls outside src/_ and no new globals outside tests (bsh/lint/style.sh, what is there today allowed by its count a file) `lint_links`: no exclusive link unlinked then linked in one go (bsh/lint/links.sh) |
| Core | `hashmaps` `arrayd` `arrayd_moves` `queue_moves` (allocated components through ecs table moves) `links_api` `links_cleanup` `flecs_wildcard_remove` (a flecs bug worked round, fails once flecs fixes it) `children` `node_graphs` `spawn_queue` |
| Maths | `maths_vectors` `maths_quaternions` |
| Physics | `physics_steps` `physics_long_frame` (30-second frames, paused drift, capped transition and fixed-Hz resume) `physics2_motion` `physics2_rotation` `physics3_motion` `physics3_rotation` `physics3_gravity` `physics3_rolling_gravity` `terrain_collisions` `terrain_ledges` (each also `_10fps` `_30fps`), gravity turned: `terrain_collisions_up` `_x` `_z` `terrain_ledges_x`, `terrain_recording` (a script of bodies compared bit for bit with a recording from before a change), collision costs: `perf_shapes` `perf_voxel_bodies` and the others in [physics.md](../modules/physics.md) |
| Octrees and chunks | `octree_*` `chunk_positions` `chunk_io` `block_table` `block_table_remap` `block_gone` `block_shifts` `chunk_sides` `vox_mesh_grid` `pipeline_syncs` `tilemap` |
| Block damage | `block_break_damage` (manual health and lethal cleanup) `block_break_dispatch` (two manual chunks, both seam directions, interior and corner edits, first gpu dispatch) `block_break_streaming` (direct neighbour unload/return around an edit) `block_break_streaming_world` (the procedural 64-break loop, a game test) `block_health` `block_crack_textured` `block_smash` `smash_chips` (a smashed block's chips are cubes of its voxels' size, place, turn, colour and light) `block_break_player` |
| Furniture | `furniture_place` `furniture_fillers` `furniture_rotation` `block_vox_hits` `block_data_queue` `block_datas_io` `doors` (open, close, swing, pass through, saved) `door_save` (a shut room in the void, saved and loaded, dark) `door_glow` (a glow stone at the far end of a shut hall in the void, past the sun's reach: the door opened lets the sun in, shut the glow alone lights it) `block_activate` (a right click uses a block) `bed_sleep` `chest_mask` `chest_lid` `chest_loot` `chest_open` (a chest opened: its lid, loot and window, an item taken, shut) |
| Terrain | `biome_heights` `biome_map` `region_place` `region_place_prior` `region_zones` `town_homes` `home_roofs` `town_maps` `town_maps_empty` `vegetation_trees` `vegetation_cover` `vegetation_chunks` `vegetation_across` `oil_flow` (oil a liquid of its own) `dungeons_spawn` `dungeon_layouts` `dungeon_chunks` `dungeon_chunk_states` `dungeon_monsters` ([dungeons](../modules/dungeons.md)) `cave_carve` `cave_worms` `cave_mouths` ([caves](../modules/caves.md)) |
| Textures | `texture_noise` `texture_outline` `texture_crack` `texture_water` `texture_graybox` `texture_voronoi` `texture_bmp` |
| Lights | `glow_light` (a fixed-seed manual chunk fixture: a sealed tunnel dark before its glow stone, light falling off beside it, dark after removal, every sample settled) `smooth_lights` `lod_lights` (coarse surface-air sampling, in-chunk and cross-chunk, against the whole-cell antithesis) `lod_chunk_lights` `block_vox_lights` `block_vox_light_sampling` `glow_relight` (a covered hole, a loaded chunk: glow stones light again) `door_light` (light through a door only open) `door_sky` (a door's light kept as a hole is dug and covered) `glow_view` (a BlockGlow block drawn past white, cpu and gpu meshes) `glow_views` (a glow stone in a brick room) `lamp_views` (a street lamp's glowing glass in a stone cave), clamp, bloom and tonemaps: bsh/tools/view_glow.sh [--lamp] |
| Backends | `bash bsh/tools/compare_backends.sh [--soft] [tests]`: each screenshot test on opengl and vulkan (real gpu), a markdown table of how much they differ and how noisy each is, results in [metrics.md](../stats/metrics.md) |
| Vulkan | `vulkan_clear` (frames clear, read back, carry on after a read back; no validation errors) `vulkan_shaders` (every program's uniforms inside its reflected blocks) `gpu_mesh_minimal` (one voxel, one upward face, exact vertex positions; `--vulkan` on host or adb) ([Vulkan rollout](../features/vulkan.md)) |
| Rendering | `vox_instance_overlap` (pure shared detector: distinct, quantised, deliberate duplicate, triple and unsorted mixed positions; vode_overlap uses the same helper) `post_processing_toggle` `post_processing_toggle_raw` (the Video setting switches the same live camera between its screen texture and direct drawing, then back, starting with post on and off; before, after and restored screenshots) `coop_skybox` (two manual direct-screen cameras, one skybox drawn round each, no game or players) `particle_glow` (Brightness 3 particles past white, brighter than 1's) `particle_mesh` (40 cubes, quads, points and 2D quads are a draw each; a cube's width, fade and brightness) `instance_views` (model_views drawn instanced, the vox instance shader) `gpu_restore` `gpu_restore_game` `gpu_links` (gpu objects let go of and made again, live counts) `lines_spawn` `lines_render` `skeleton_render` `vox_instance_render` `terrain_render` `mesh_colors_wait` (a remesh waiting on its lights keeps its old colors on the gpu) `block_vox_light_sampling` `block_vox_lights` `model_views` `body_views` `punch_views` `walk_views` `outline_views` (camera outlines on then off: lines round models, a see through slime's ring, the background untouched, the setting unsupported only where it can't run: doc/features/outlines.md) |
| Models | `wfc` (wave function collapse: patches, seeds, rules) `block_motif` (each bold pattern read back: solid, on every side, its shape, its second and third colours) `furniture_surfaces` (each material on a box: no voxel comes or goes, 2 shades or more, only its own colour's, the same from its seed) `model_nodes` (fill, box, paint, sprinkle on voxels) `model_shapes` (the shape nodes on graphs of its own: an ellipsoid, cylinder, cone and box filled, lobes without a pinch, a head's neck and eyes, the cookie's chips and crumbs; one piece, mirrored) `realm_models` (a game test: zoxel's realm models one piece, body parts mirrored, the head's neck and eyes, the chest without a pinch, the cookie's chips standing out) |
| Cameras | `xr_stick` (manual floor and wall, fixed frame times; the complete two-legged body, eyes and view scale settle before the first speed sample) `xr_frustum` (288 fixed eye corners through the production angle union, projection and planes) `xr_frustum_world` (the moving-head simulator soak, a game test) `camera_viewports` `camera_projection` `camera_orthographic` `camera_look_at` `camera_viewport_spawn` `camera_downscale` `camera_frustum` `camera_filter` `eyelids` `hdr_target` `hdr_bloom` `hdr_viewport_bloom` (bloom through a viewport camera's screen texture) `hdr_output` `hdr_output_switch` (hdr10 output's pq encode, `--vulkan`) `hdr_output_screen` (greyed and off on an sdr screen, `--vulkan --visible --hdr`) |
| Sound and music | `sound_mixer` `sound_formats` `sound_instruments` `sound_balance` `voice_sounds` `hit_sounds` `hit_sound_links` `music_*` |
| Body and gear | `parts` `clothes` `npc_skeletons` `skeleton_reach` `guard_pitch` (the raised guard looking up and down) `arm_guard` (an arm hangs and swings, up only as it's used, eased down) `punch_motion` (a bare skeleton's guard, pulled back elbow, reach and fist at the hit) `bone_pose` (a near body's bone turns to its pose, not past it) `held_view` (a held block from first person, in the void) `held_item` `held_block` `sword_off` (a sword taken off the back stays where it's put, one given is worn; two of a kind take two slots) `free_roam_pose` (the pose kept while the camera roams) `dialogue_aim` (the view at a speaker's head's middle) `mirror_hat` (the mirror follows a hat changed) |
| Text and ui | `navigation_begin` (automatic first selection and a newly opened window superseding an old valid target) `navigation_spatial` (exact neighbours in irregular layouts and across windows) `text_data` `text_order` `font_glyphs` `font_fill` `font_glyphs_fill` `texture_lines` `load_lids` `mouse_click` `ui_leaks` `tooltips` `options_toggle` `options_disabled` (a greyed setting: its toggle not clicked, its slider not dragged or stepped by a gamepad) `scroll_wheel` `list_order` `ui_layout` `exit_menu` `exit_game` `options_tabs` (the options menu's tabs, a window of tabs) `all_items` (the all items cheat gives every realm item) |
| Game | `character_home_save` (bed respawn round-trip and legacy save prefix) `character_model_seed` `zoxel_block_motifs` (a realm's soils, stones and sands share no pattern till all are used) `block_seed` `raycast_stability` `npc_far_hidden` `load_games` `player_spawn` `continue_game` `end_game_cleanup` `stream_npcs` `npc_attack_void` `npc_attacks` `body_drops` (a death drops a body part rarely, not the whole body) `villager_guard` (a villager fights a slime it sees) `slime_tentacle_wall` (a wall stops a tentacle) `npc_speed` (a slime slow and slow witted, a villager quicker) `population` `region_population` `npc_leash` `player_respawn` `footsteps` `parts` `action_wheel` `item_split` `resume_no_punch` `crouch` `view_hits` (a punch hits the same block in first and third person, no crosshair in third) `walk_bob` (the head bobs once a step, smoothly, the first person view a third of it) `auto_jump` (walking into a step jumps onto it) `jump_tap` (the jump key held at 240 frames a second, tapped, tapped just before it lands) `jump_uneven` (a hitch as it jumps: as high) `doorway` `tight_gap` (turned in a doorway, a body stays on its floor and turns to fit a little a frame) `step_gap` (jumps up a step into a gap 2 blocks tall, a house's door) `bed_wake_pad` (a gamepad asleep: Wake selected, A wakes) `bed_respawn` (faster regen asleep, respawns at the bed) `split_screen_game` (coop joined on the menu, a new game in the whole world at Block Res 5: the players' bones alike) `gravity_cube` (a gravity cube's field, bodies flipped) `gravity_cube_model` (its blueprint: seeded, windows, neon) `gravity_flip` (a character flipped onto a ceiling: upside down, its heading kept, jumps down) `gravity_cube_vode` (a placed cube plays its frames, its on ones once on) `editor` `walk_view` (running and walking over blocks holds the first person view) `camera_mode_presses` (each F2 or R3 press changes first to third person or back, once) `player_camera` (a body in the void: third person starts behind it, S backs towards a still camera, first person is back at its eyes) `touch_play` `touch_punch` (a tapped punch holds the view, its button clear of the jump one) `icon_tooltip` (an item icon's tooltip: how many, or the slot its gear goes in) `touch_actions` (fake-touch tooltip/frame selection, hold particles and pickup, held icon/quantity, cleanup and tap placement) |
| Local coop | `coop_streamers` (terrain lods from the closest player's streamer) `coop_skybox` (a skybox round each camera) `coop_homes` (players spawn at their own homes in one town) `coop_billboards` (3D uis face each camera that draws them) `coop_saves` (each player its own save, player2.dat) `coop_continue` (a saved coop game, each loads at its own position) `coop_gamepad_reconnect` (a gamepad unplugged and back in, its player gets it) `coop_join_continue` (a new second player in a loaded game, in the first one's town) `coop_map_markers` (the other player on the minimap, on its edge when far) `coop_respawn` (the second player dies and respawns, the first plays on) |
| Quests | `quest_tracking` `quest_dialogue` |
| Networking | `network_ip_endpoints` (byte4, sockaddr and endpoint text) `network_udp_loopback` (a net player's connect makes the room a connection for its endpoint) `network_udp_queue_drain` (a message then connects, from two players in one frame: every datagram drained, a connection each) `network_room_reconnect` (connecting twice keeps one connection) `network_room_rebind` (a deleted room's port opens again) `network_reliable_resend` (a reliable packet to nobody resent till a room acks it) `network_packet_filter` (a reliable packet queued once, unknown and broken ones never) `network_discover` (a browsing net player lists a host's room once) `network_room_join` (two joins: peer ids, the realm seed, each hears of the other) `network_transform_relay` (a transform relayed to the other peer, no echo, stale and broken ones dropped) `network_peer_leave` (a peer leaving is gone from the room and the others) `network_body_follow` (a peer's body steered to its position, turned, put there when far) `network_menu_rooms` (Multiplayer lists a room, its footer's Host picks how) `network_join_game` (a room's row joined: its realm loads, the character streams to the room) `network_host_game` (a hosted game's room, a client's body in it, the pause label) `network_voxels` (block edits: a host's reach its client, a client's applied and echoed, a peer joining is sent them) `network_pair` (two seeded processes: a host and a client, each sees the other's body move and the other's placed block; placement waits for its chunk and queue), rooms and players from their prefabs on loopback, see [networking.md](../modules/networking.md) |
| Streaming | `terrain_delete` / `terrain_delete_large` (three active-spawn deletion cycles; run the large case with `--stress` so the runner doesn't add `--tiny`) `place_mesh_top` `no_lods` (the setting refines and restores a stationary loaded column, including block-vox depth; new tunks start at their requested LOD) `stream_unload` (land the stream leaves is unloaded a little a frame, kept if the streamer comes back first, the same frame too) `vode_fade_out` (a block vox streamed out fades out, turns back loaded again mid fade, goes at once with its chunk deleted) `stream_seams` (27 manual chunks, exact border counts, LODs on all axes, staged replacement, edits and liquid; actual cpu or gpu meshes against an independent oracle on transition and settled frames) `stream_seams_world` (the procedural streaming soak, a game test) `chunk_mesh_flicker` (the procedural walking soak, a game test: no chunk blank, half-built gpu mesh, new seam, dark/early face flash or never-lit swap; upward-surface and mixed-geometry brightness means logged separately) `lod_light_flash` (27 manual chunks, adjacent refines, unload/replacement and coarsening: drawn-face flashes, early light bakes, never-lit chunks and the swap's neighbour-light wait) `lod_light_flash_world` (the far-16 procedural walk, a game test; 17906 flashes before its fix, 0 after) `lod_flyby` (a camera flying the terrain, recorded, its frames' blinks and light pops: `bash bsh/tools/flyby.sh`, unfinished, todo) |
| Performance | `perf_terrain` (terrain alone, no player, npcs, hud or particles: its load, 8 seconds idle, 6 stream steps,
each phase's frames; the cleanest numbers for terrain and meshing, `tst/perf_terrain.bmp` its view) `perf_place` (a block placed in a chunk just walked into, and again: its slowest frame, its systems but rendering, the meshes it rebuilds; doc/engine/experiments.md) `perf_idle` (idle rendering: frames a second standing still once streaming settles, either backend; was `render_fps`, numbers in [metrics.md](../stats/metrics.md)) `perf_stream` (stream remeshing: how long each chunk step takes to settle, the frames while it streams; reading
both: "Reading the perf numbers" below) `perf_fly` `perf_stream_game` (the whole game on a fixed seed, walked then flown along a set path through a town at a fixed dt: stream steps (wall seconds from a tunk crossing till its chunks settle at their lod, unsettled if the next crossing comes first) median, p95 and unsettled count, chunks a second, frame ms median, p95 and slowest, hitches over 33ms) `perf_vode_edits` (block voxes placed, spawned, removed, deleted: each phase's median and spread over rounds) `mass_spawn` `mass_delete` `physics2_perf` `physics3_perf` |

Perf tests: `zox_tst_set_perf(name)` marks one (`[tst] perf: <name>`), `zox_tst_perf("what", value, "ms")` logs each
headline number (`[tst] [perf] <test> <what> [<value>] <unit>`, lower is better). `bash bsh/tests/perf.sh` runs them all and
prints each number against its last, `--save` adds that as a section for the commit to doc/stats/perf.md (newest first,
committed with the change it measures, so git keeps the history; >10% flagged). `bash bsh/tests/perf.sh perf_wfc` runs one.

Stress tests: `zox_tst_set_stress(name)` marks one (`[tst] stress: <name>`). A stress test puts a big load on (many
chunks, block voxes, edits) and checks correctness under it: nothing lost, no dangling links, a frame budget kept (no
frame past a cap); it logs its numbers as a perf test does. Out of `tst.sh all`, `bsh/tests/perf.sh` and CI:
`bash bsh/tst.sh stress` runs them all, each alone at far 10 (a size passed wins). A perf test measures a fixed workload
for before and after; a stress test checks a big one holds. `vode_edits_stress` (perf_vode_edits' rounds over six
chunks, 4608 block voxes a round) and `vox_instances_stress` (1000 to 16000 instances) are stress tests;
`perf_vode_edits` stays the perf benchmark (768 block voxes, the same code).

Perf runs: compare on the same land and machine state. `zox_tst_seed=666` gives new games a fixed seed (random land
swung perf_fly 319 to 851 frames), `--stress --far 8` the far distance played with, `--gpu` the real gpu (stop Moss first,
it shares it), e.g. `zox_tst_seed=666 bash bsh/tst.sh perf_fly --gpu --stress --far 8`. perf_fly logs the queue, its
slots by kind and the near lod latency (doc/features/streaming.md).

### Reading the perf numbers (perf_idle, perf_stream)

Scale changes the numbers: a tiny world has none of the far lods that are most of the terrain. Run alone, the
streaming perf tests (tst.sh's `perf_tests`) run at far 8; in a full run (`all`) they're tiny, a smoke run. Each logs
its scale first (`<test> scale [opengl] far [8] vertical [3] meshing [cpu] build [debug]`), marked when it's small;
compare numbers of the same scale and build only. For the game's full distance: `--far 16 --release`. `perf_meshing`
doesn't stream: its numbers are the same at any scale (doc/stats/results.md, Meshing speed).

`perf_terrain` logs the same block three times, `perf_terrain load`, `perf_terrain idle` and `perf_terrain stream`,
with the load's settle time and the steps' (a world with only terrain in it: use it for terrain and meshing numbers,
the others for the whole game). Both others log one block from `src/terrains/voxel/tst/frames.c`, labelled with what was measured (backend, far, vertical, cpu or
gpu meshing). `perf_idle` measures 8 seconds standing still once streaming settles (idle rendering), `perf_stream`
every frame from its first chunk step to its last settling (stream remeshing):

```
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: steps [6] settle in seconds average [0.267] fastest [0.242] slowest [0.300]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frames [162] in [1.60s]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: fps average [101.2] 1% low [53.3]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frame ms fastest [4.12] median [9.62] average [9.88] 99th [18.08] slowest [18.75]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frames over 16.7ms (under 60fps) [5], over 33.3ms (under 30fps) [0]
```

- `steps` (perf_stream only): the player moves a chunk at a time; a step settles when streaming moved, and no chunk is
  generating, building sides or meshes, or swapping lods. Lower is better.
- `frames`, seconds: how many frames were measured, over how long (more frames, steadier numbers).
- `fps average`: frames / seconds. `1% low`: the slowest 1% of frames' average, as fps (what stutter feels like).
- `frame ms`: fastest, median (the usual frame), average, 99th percentile (1 frame in 100 is slower), slowest (the
  worst spike).
- frames over 8.3ms (120 fps, the target: steady frames, VR), 11.1ms and 13.9ms (90 and 72 fps, headsets), 16.7ms
  and 33.3ms (60 and 30 fps).
- the test's own time is left out (`zox_tst_frames_exclude`): perf_stream and perf_terrain walk every chunk each frame
  to see if streaming settled, ~13ms a frame at far 32, which was counted as the game's before 2026-11-21.
- profiled (perf_stream, perf_terrain's stream, `--profile`): a system's time is its longest run on one thread (its
  biggest piece of work), the frame's systems time the union of their spans (`zox_sys_on_begin` to `zox_sys_on_end`,
  test builds), an average frame split into systems, merges, observers and the rest, each slow frame's largest gap
  between systems (a big merge shows there), and systems with no span (their time is only flecs' estimate).
- `perf_idle` also logs the chunk meshes and vox instances a frame draws, and fails if standing still dirties any chunk
  mesh. This separates redundant rebuilds from the cost of drawing the settled geometry.

For numbers to compare: a release build on the real gpu, the same seed and land, nothing else running:
`zox_tst_seed=666 bash bsh/tst.sh perf_idle --release --gpu --nouis --stress --far 8 [--vulkan] [--gpu_meshing]`
(`--far 32 --vertical 4` for a big world). Results go in [metrics.md](../stats/metrics.md).

The full list with descriptions: the comment at the top of each test, or `bash bsh/tst.sh list`.

## Looking at blocks and models
- A model or block model: `bash bsh/tools/model.sh <name>` (tst model_views, 4 views on gray) -> tst/models/<name>.png
- An animated block (water): `bash bsh/tst.sh block_frames` -> tst/blocks/<block>_frames.bmp, its frames in a row,
  its first tiled 2 x 2 (seams) and its last then first (the loop); checks they change, loop and tile
- Water in the world: `bash bsh/tst.sh sea_level` -> tst/sea.bmp and sea_later.bmp, looking down at open water
- Chunks without terrain: zox_tst_chunk3_parent_ready (src/lights/tst/chunk3_parent.c) makes a realm, then a chunk
  parent of its own with 3 x 3 x 3 all air chunks, lit (the top layer under the sky); edit them with their
  VoxelNodeQueue, find blocks by what they are (zox_tst_chunks_block: material, light). For lights, meshes and edits
  in and between chunks: no streaming to wait on (tst water_light, chunk_uvs). It returns 0 again while an edit
  meshes and lights, so a test edits then waits on it, not on a time
- The world without a player: zox_tst_world_ready (src/controllers/tst/world_only.c) makes a realm and terrain on
  the main menu (register the test with zox_tst_set_setup(name, NULL, 1)); nothing streams until the test adds a
  streamer: spawn_streamer, or a camera (spawn_viewport_camera, prefab_add_streamer, StreamLink to the terrain),
  with StreamerLevel 1 (0 streams regions and towns only); for a picture, nohud and the menu view's Invisible
  (tst sea_level: one camera; tst two_streamers: two streamers, the terrain streams round each)

### Isolated module tests

Build a standalone executable with `bash bsh/build.sh --module collections`.
It imports Core and the selected module's dependency closure into a Flecs world, dependencies before consumers.
Module builds and their test runner are currently headless. App and render scenarios remain in the full game host until
their isolated fixtures are ready. Running a module executable directly advances the world one frame and exits. The core,
engine and prerequisite modules through Tunks are enrolled in CI.

```bash
bash bsh/tst.sh list --module _
bash bsh/tst.sh maths_noise_seed --module maths
bash bsh/tst.sh octree_components --module collections
bash bsh/tst.sh all --module transforms
```

The list and `all --module` suite include tests owned by the selected module and its source-owned internal namespaces,
not tests repeated from its dependencies. Each module has its own test binary, so `--nobuild` reuses the selected
module's build. Module builds link `res` beside the executable for file-fixture tests. The parallel runner prints every
shard's ordinary per-test log and fails if discovered and completed counts differ. A module with no registered tests fails
by default rather than reporting a false green; `zox_tst_allow_empty=1` explicitly permits an empty suite. CI sets that
allowance for dynamically enrolled compile-only modules.

By name with no `--module`, `bash bsh/tst.sh <name>` runs a module-owned test (one its module's suite runs, as CI does:
headless, or app in an opted-in module) in its module build: it lists the full app's registry, finds the test's module
and runs it as `<name> --module <module>`. Their fixtures assume a module build (a realm with no seed, a camera with no
raycast origin), the full app's observers crash on them. `--unity` runs it in the full (unified) app instead, a fallback.
Other tests (game, tools, perf, app tests of modules not opted in) run in the full app as before.

Tests that need the full app or a render fixture call `zox_tst_set_app(name)` after registration. Game tests are app
tests automatically. The module runner always discovers its owned headless tests. A module whose complete isolated app suite
has passed is opted in through `verified_modules` in `bsh/tst.sh` (currently `dialogues` and `sounds`). If the registry discovers app
tests in an opted-in module, the runner adds one SDL/OpenGL binary (`--vulkan` selects Vulkan) and includes those tests
automatically; no test-name list is maintained. Other modules stay headless and their app tests remain in the full host.
The full-binary shards exclude module-owned headless tests and app tests owned by opted-in modules.
See [Module tests](../todo/modularity.md#module-tests) for outstanding fixtures. When app-only sources would add higher-layer dependencies,
guard their includes and registration with `#ifndef zox_module_universe`; the source validator follows the same exclusion.
Keep pure tests in the unguarded portion instead of excluding a whole mixed file. Do not let an app-only test wait for a
fixture that an isolated executable never spawns. Pure tests need no marker. `zox_tst_ui_fixture_setup` proved a minimal
SDL app, mouse, UI camera, canvas and file-manager fixture with `hold_animation`. A large integration-only residue is a signal
to reduce incidental module dependencies, not a target to hide by filtering tests out of module runs.

CI builds and runs each enrolled module on Linux. Their results join the main report as `<module>/<test>`, with missing
module suites reported alongside missing shards. Dependencies are inferred from source and validated in generated module
order; there is no dependency allow-list to edit. CI's matrix comes from `bash bsh/devops/module_deps.sh --list`, so new
modules enroll automatically. Generate the human-readable dependency list with `bash bsh/devops/module_deps_doc.sh`; it
writes [stats/dependencies.md](../stats/dependencies.md).

Run `bash bsh/build.sh --module <name>` to see violations locally. Diagnostics
identify the consumer, provider, source file, line and symbol or include. Fix a
manual cross-module `extern` by using the provider's public interface. For a
cycle, move the shared definition to a lower module or remove the reverse
reference. The source scan covers module C files and hand-written headers,
including tests. Component fields use their owning Flecs namespace (for example `sounds.Sound`), as
[Architecture](architecture.md#component-names-carry-their-module) describes. The isolated compile and link also check
the active build configuration. Modules awaiting enrollment still use inferred dependencies.
