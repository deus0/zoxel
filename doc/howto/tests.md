# Fast Tests

How to make an automated test small and fast, so it catches an edge case every run without costing the suite.
Writing tests in general, tst.sh and every test by area: [engine/tests.md](../engine/tests.md). What a test can start
with and what each costs: [onboarding.md](onboarding.md) (Small and fast).

## Test the function, set its data by hand

When a bug lives in one function, call that function on data you build yourself, not through a world that has to get
there on its own.

- **The example: `tst dark_last_step`** ([src/lights/tst/dark_last_step.c](../../src/lights/tst/dark_last_step.c)).
  The bug: a dark reaching a voxel on its last step darkened it without looking round it, so a glow stone beside it
  never relit (a home stayed dark once its door shut).
  - Through the game (`home_door_glow`): a town, its homes, every door opened and shut. It took ~30s and failed ~1 run
    in 3, depending on the path the dark took.
  - Through one chunk (an air chunk, a sealed room, a glow stone in its roof): 20-27s, almost all of it the chunk's
    sunlight being taken out of the room. It still didn't hit the case: the dark rarely reaches that voxel on its
    last step.
  - Set by hand: a light octree of depth 2, a glow stone's voxel, the air under it darkened as a dark's start does,
    then `dark_flood_light` with its distance spent. One frame, the same every run, and it fails on the old code.
- **Build only what the function reads.** `dark_flood_light` takes octrees, queues, a solidity and a glow table: an
  octree set with `set_VoxelNode` / `set_LightOctree`, queues made with `i_LightQueue`, tables as plain arrays. Pass
  NULL for what it handles missing (neighbour chunks, actives).
- **Do not depend on generated game content for an engine test.** Do not search a generated realm for a real grass block,
  NPC, house or asset and hope the world supplied the case. Build the block/model/character data directly. A test that
  needs those generated flows is an integration or game test, not the owning module's minimal regression.
- **Use a geometry primitive for a platform material smoke.** `render_smoke` spawns one red cube, not terrain data:
  it covers the mesh upload, material shader and camera output, then requires red pixels in the centre screenshot.
  Terrain generation, block lighting and chunk meshes belong in their own tests. `render_smoke`, `terrain_smoke`,
  `liquid_smoke` and `liquids_smoke` set `--noskybox` and `--nopost` in their own setup on every platform, so screenshots contain only the
  fixture and its clear colour. A noisy skybox can accept a blank mesh; tests of those effects must keep them enabled.
- **Put the case in directly**, the input that's rare in play: a distance of 0, a voxel at a chunk's edge, an empty
  queue, a value at its limit. Don't wait for the world to make it.
- **Check what the function does**, not what the world shows later: here, the light it queues back. The world turning
  that into light and a mesh is checked by other tests.
- **Prove it with the bug back**: put the old code back, see it fail (this one: no light queued), then restore.
- **Put the unit test beside the behavior's owner.** Generic navigator selection belongs in `ui/navigation` with a generic
  window (`navigation_begin`), not under dialogues just because that is where the symptom appeared. Keep real feature input
  in a game test such as `npc_talk`. Do not make a lower module depend on higher-level test helpers.
- **Free temporary array components after setting them.** `zox_set_ptr` copies the value into the entity; dispose the local
  afterward, as the mesh/texture helpers and `spawn_text` do. Component move hooks must free a live destination before
  overwriting it. `cloud_cleanup`, `spawn_queue`, `model_process_cleanup` and the memory-build text lifecycle cover these
  paths without a game flow.

## Movement and anything timed is measured on a fixed clock

A test that measures anything moving (a distance, speed, bob, lean, turn, steps, an animation's pose) or timed (how long
something lasts, waits or takes to come back) runs at a fixed time
step, never the machine's clock (2026-12-25). On a busy machine frames are longer, so the same code measures differently.

- **The engine's frames**: `zox_tst_step(1.0 / 60)` first in its ready function. Every frame is that long, run as fast as it can.
- **Only the systems it checks**: set `zox_delta_time`, `zox_run` each in its phases' order, thousands of frames in one
  ready, as `zox_tst_loco_run` ([walk_body.c](../../src/bones/tst/walk_body.c)). Prefer it: a whole engine's frame is about 13ms.
- **Slow frames are a case, not an accident**: to check 15 frames a second, step by `1.0 / 15`.
- **Prove it**: run it alone and beside other tests, its numbers come out the same.
- **The example, `walk_bob`**: on the machine's clock the view bobbed 1.22 to 1.24cm alone and 1.30 beside two other tests,
  over its limit. On a fixed step it's 1.23 every run, busy or not. The limit was right, the clock wasn't.

## Reuse fixture helpers

Before writing a setup, check the owning module's `tst/` fixtures and share a helper that already builds the same data.
Add new reusable helpers beside the module that owns the data, with their assumptions and reset behavior documented.
Do not copy a fixture or make a lower module call a higher module's helper.

- `zox_tst_step(1.0 / 60)` (`_/tst/_.c`): the test's clock, every frame that long and run as fast as it can: a wait of two
  seconds is 120 frames, the same on any machine. Timeouts stay the wall's.
- `zox_tst_clock_prepare` / `zox_tst_clock_tick` (`physics/tst/common.c`): fixed-dt frames and simulated time.
- `zox_tst_world_ready` (`terrains/voxel/tst/world_only.c`): an explicit realm and terrain without an app or player.
- `zox_tst_air_chunk` (`terrains/voxel/tst/air_chunk.c`): one direct, full-detail empty chunk; no streaming or world generation.
- `zox_tst_vox_value` (`terrains/voxel/tst/vox_blocks.c`): block voxes of the fixture's own in `zox_tst_world_ready`'s realm,
  a single, a wide (2 x 1 x 1) and a tall (1 x 2 x 1), their models filled by hand, and a ground block; no realm content looked up.
- `zox_tst_body_ready` (`characters/tst/character.c`): a model-less character with explicit collision dimensions and a skeleton; it does not require generated heads or other body parts.
- `zox_tst_box_body_add` (`parts/tst/box_body.c`): box body parts (chest, head, hips, thighs, calves, feet) put in a
  fixture realm before `zox_tst_body_ready` spawns its character: a body built from parts, no generated models.
  `zox_tst_box_arms_add` adds arms, a hand's fingers (an `ItemVox` finger box under it, as a game's hand) too.
- `zox_tst_xs_fixture_ready` (`xr/tst/body_fixture.c`): the XR simulator's player, its box body (arms and fingers)
  settled on hand-built floors, no menus, realm generation or streaming (~5s). `zox_tst_xr_huds_ready`
  (`xr/tst/huds_fixture.c`) puts it in play by the game's and player's states: the huds spawn as a game's (stat
  bars, action bar), three stats on the character; the XR huds, windows, terminal, fps and pointer tests use it.
- `zox_tst_combat_character` / `zox_tst_combat_health` (`skills/tst/combat_fixture.c`): stationary void characters with health, no terrain or generated game data.
- `zox_tst_tc_spawn_terrain` / `zox_tst_tc_spawn_body` (`terrains/voxel/collisions/tst/frame.c`): hand-built terrain and bodies.
- `zox_tst_ui_fixture_canvas` (`ui/tst/fixtures.c`): the game-hosted tests reuse the boot player's canvas. In an isolated
  module, `zox_tst_ui_fixture_setup` instead spawns only the app, file manager, mouse, plain player entity, UI camera and
  canvas; automatic game-player spawning is disabled. `hold_animation` shows how to register this setup for an app test.
- `zox_tst_chunk_mesh_faces` / `zox_tst_mesh_faces` (`terrains/voxel/tst/light_helpers.c`): shared mesh reads for CPU and GPU meshes.
- `zox_load_bmp` (`graphics/fun/bmp.c`) / `zox_tst_pixel` (`saves/tst/files.c`): algorithmic checks of a requested capture.

## Render tests

- **The smallest window its checks need.** A test's window is 320x180 in software unless it says
  otherwise (`bsh/tst.sh`, 2026-12-24: at the app's 1280x720 drawing was a third of a whole game test), and the full
  size with `--gpu` or run as a tool (`bsh/tool.sh`). A 1280x720 screenshot is 2.7 MB, 64x64 is 12 KB. A check that reads a few pixels (a cube drawn, a colour past a threshold, two shots
  differing) gets a small window: `zox_tst_set_args("render_smoke", "--window 64x64")` beside its `zox_tst_add`. Its
  list says `[tst] args: <name> <args>` and `bsh/tst.sh` launches it with them; any app argument works there.
  `bash bsh/tool.sh test_windows` lists every test's window, whether its file reads the screen and the KB its
  screenshots take under `tst/`, biggest screenshot first: the window column shows what each test sets, or the
  default, so a test that grew a big window is easy to spot.
- **A setting swept, not copied.** A test that must hold at every value of a setting (Block Res) is swept over it:
  `zox_tst_set_sweep("clothes", "--block-res", 4, block_depth_limits.y)`. Its list says `[tst] sweep: <name> <arg>
  <from> <to>`; `bsh/tst.sh` runs it a process a value (logs `<name>_<value>.log`), failing if any does. Never a copy
  of the test per value (`clothes_res6`).
- **Size the checks to the window**: pixel positions from the screenshot's size or a projection (`camera_project_point`,
  a cell of `viewport_grid_cell`), never fixed coordinates, so a test runs at any size. A test whose subject has a
  size (ui layout, text, a window's dock) keeps the window it needs, set by `--window WxH` too: 640x360 holds
  every menu. An XR test that reads an eye's middle takes a square one (`xr_ui_over`, 240x240).
- **A load's dark wait is skipped**: `zox_tst_player_spawn_ready` and what waits through it end the 3 seconds a load stays
  dark (`zox_tst_skip_fade`); a test that waits on a load its own way calls it too.
- **Wait on the event, step by a fixed step.** Not on seconds or a count of frames: each is right on one machine only. Run the
  system and check at once, or wait on what it changes; what moves by time goes by a fixed step (`zox_delta_time_override`
  at 1/60 each frame) ([the order to try](../engine/tests.md#timing-sensitive-tests)).
- **A picture waits for the view**: the screen fades in from black as the app starts, and the eyes take a second to open
  after a load (`CameraLids`), both by the clock, so a small window draws many frames before either ends. Wait for the
  state (`mesh_fade`) or for two shots that match and are lit (`gpu_restore`), never for a number of frames.
- **Two pictures compared are from one place**: the camera sits on a breathing head and moves a pixel in time, more on a
  slow machine. Take it off the head (`mesh_fade`), and turn the film grain off (`zox_noise_strength`).
- **Two pictures compared are lit too**: two black ones match, so check there is something in them.
- **Shot the least**: one shot per state checked; outputs live in `tst/<folder>/<test>/`, every run overwrites them.
- **Antithesis at the small size**: break the drawing (a black shader, no mesh) and see the check fail at that window,
  a check at 64x64 must still tell a drawn frame from an empty one.

## Software or the GPU

- `bsh/tst.sh` renders in software by default: llvmpipe (GL), lavapipe (Vulkan), offscreen, no GPU or display needed,
  at `--tst-timescale 2`. Its times are software times: GPU meshing's compute and every pixel run on the CPU, so a
  perf number from it isn't the game's (a 1280x720 window there cost a terrain load 60%).
- The real GPU with no display (a headset on the cable, the screen off): a Vulkan build, `SDL_VIDEODRIVER=offscreen`
  and no lavapipe override; the log's first lines say `vulkan device [AMD Radeon 780M Graphics (RADV PHOENIX)]`.
  A test, straight from its build (`zox_extra_dflags="-Dzox_tests"`, doc/stats/metrics.md's perf_vk):

      cd bin/perf_vk && zox_tst_seed=666 SDL_VIDEODRIVER=offscreen stdbuf -oL -eL \
          ./perf_vk.bin --tst perf_terrain --stress --far 8 --vertical 3 --gpu_meshing --novsync --mute

  The game: `bash bsh/tool.sh profile` (doc/howto/profiling.md).
- What gets in the way: a sandboxed shell hides /dev/dri (Vulkan falls back to lavapipe, GL can't start: run outside
  it); GL offscreen on the GPU hangs at its EGL device (use Vulkan); a game killed by `timeout` loses its buffered logs
  (`stdbuf -oL -eL`).
- `bash bsh/tst.sh help`: which command for what. `--gpu --vulkan` goes offscreen by itself without a display
  (2026-12-22), so a perf test needs no more than its flags there; `--gpu` alone says it needs one.

## When a world is needed

- **Start at the part you check, not at the main menu** (2026-12-25): a game flow is split into its parts, each a small test on a
  fixture that begins there: a save written by hand to load, a player put in a paused game to leave, one chunk and one npc to
  free. The whole flow, start to end, stays one manual test at most (`bash bsh/tests/game_flows.sh`).
- The least it needs: a void, an air chunk, the menus' camera ([onboarding.md](onboarding.md), Small and fast).
- **Wait on what you check**, not everything settling: one voxel's light, not the whole chunk's. Waiting for a chunk's
  sunlight to settle was most of `glow_views`' and `door_glow`'s time.
- **Check the engine, not a design choice** (2026-12-24): that light spreads from a glow stone is a test, that every room has
  one is design and changes freely. Such a check goes, the engine's part keeps a small test of its own.
- **Wait for the whole state the assertions need.** `player_spawn` waits directly for `Grounded == ground_state_grounded`,
  air at the character's origin and solid ground within four blocks below, on the flat one-column test fixture. It has no
  fixed settling delay: waiting for the required physical state is both deterministic and faster; none of those assertions
  is relaxed.
- **No second edit on one voxel in a frame**: two edits queued for one voxel, the second one wins. A room's walls laid
  over its glow stone's spot left bricks there; its light at placement still lit the room once, so the test looked right
  and checked nothing.
- **Read mesh faces with the shared helper**: `zox_tst_chunk_mesh_faces` and `zox_tst_mesh_faces`
  (`src/terrains/voxel/tst/light_helpers.c`) read actual CPU vertices/colors or GPU buffers, with corners and sky/block
  light in the same form. Upload can leave zero-length CPU arrays or remove those components; that is not a blank mesh or
  a light flash. A direct mesh check can use published `MeshRenderCount` (indices), falling back to CPU `MeshVertices`;
  do not require CPU vertices from a GPU-only mesh. Include `light_helpers.c` before the test that uses them rather than
  adding another mesh traversal.
  For hidden-face oracles, use `get_block_materials` and `block_material_hides` for the drawn mesh's material. A nonzero
  voxel is not necessarily a hiding solid: models and other materials differ, and `terrain_voxel_at` returns `-1` for a
  missing chunk.
- **Trim unused chunk layers**: the chunk-parent fixture defaults to 27 chunks (`zox_tst_chunks_y_min = -1`,
  `zox_tst_chunks_y_max = 1`). Set both bounds before the fixture spawns: `0` and `1` builds the middle and top 18;
  `0` and `0` builds only the middle 9. The top and bottom bounds get their sky and beam caps.
- **Remap coordinates when lowering depth**: a chunk's side is `1 << depth`, and its y layer is `floor(y / side)`.
  Lowering depth can halve meshing work, but only after moving the fixture's blocks into existing chunks and proving
  the same checks and antithesis. Exact LOD lighting is not interchangeable at different depths; keep the original
  depth when the sampled light is the point of the test.

## Reports and isolated runs

- Run `bash bsh/tests/core.sh` on Linux to compile Core with Flecs alone and run every test Core registers.
- Run `bash bsh/tests/all.sh` to verify the game in parallel native test shards, one for every two cores (`zox_tst_jobs=<n>` sets them). The runner builds once; each shard gets two cores, one software rendering thread, its own fixture directory and eight network ports.
  Follow the first shard with `tail -f tst/shard_1/run.log`. Results go to `tst/results_1.tsv` through `tst/results_8.tsv`. The runner waits for every shard, prints its ordinary per-test output and returns nonzero if any failed. Empty suites fail unless `zox_tst_allow_empty=1` is explicit.
  Use `bash bsh/tests/all.sh --nobuild` to repeat a run against the same binary. CI checks platform builds separately. To include that check locally, also run `bash bsh/tst.sh lint_builds`.
- **Build and test in separate targets when runs overlap**: `zox_tst_dir=<name>` writes logs under `tst/<name>/` and the executable under `tst/bin/tst_<name>/`. Two runners must not use the same output target. To reuse that binary with `--nobuild` and fresh logs, set both explicitly: `zox_tst_out=tst_<build> zox_tst_dir=tst/<logs> bash bsh/tst.sh <test> --nobuild`.
- **A test that passes keeps its own time** in [tests.md](../stats/tests.md): its seconds, the date and the system, no full run needed (`bsh/tests/times.sh`). Its row stays as it is while it's within a quarter of the last and under a week old, so most runs change nothing to commit. The next run says how long it takes before it starts. CI's runs, `--gdb`, `--stress` and `--release` aren't kept.
- **Regenerate the full report with `bash bsh/tests/report.sh`**. It reads `tst/results.tsv` and replaces `doc/stats/tests.md` with the run's summary, duration bands, failures and per-test timings. Optional arguments are a different TSV and output path: `bash bsh/tests/report.sh tst/results.tsv tst/report_preview.md`.
- The usual complete sequence is `bash bsh/tst.sh all`, then `bash bsh/tests/report.sh`. The report script returns nonzero when the run had failures.
- CI's `bsh/tools/tst_report.sh` also merges `results_web.tsv` and Android's `results.tsv` as `web/<test>` and `android/<test>`.
  Both platform runners write results on pass and failure, and their jobs upload them on both paths. `bash bsh/tests/web_tst.sh`
  is the Web smoke suite; its full game-flow scenarios stay on native/device runners, while `player_spawn_gate` exercises
  the real spawn system against one fixture chunk. Android uses `bash bsh/android/tst.sh <apk>` on a connected device.

### Module isolation follow-ups

After a module's complete isolated app suite passes, opt the module in through `verified_modules` in `bsh/tst.sh` (currently
`dialogues` and `sounds`). The runner discovers owned `app` registrations automatically and builds a rendered binary only when an
opted-in module has any. It checks their ownership in the rendered registry and includes them with the headless tests; no
per-test selection is maintained. Full-app shards exclude app tests owned by opted-in modules and all module-owned headless
tests. Other modules' app fixtures continue to run in the full host. A test that needs the full game (its menus, its screen) in an opted-in module is registered under
`#ifndef zox_module_universe` and marked `zox_tst_set_full`: the full-app shards keep it (marked `app` it ran in no suite). A test excluded by `#ifndef zox_module_universe` but
not marked `app` runs in neither suite. `bash bsh/tst.sh <name>` runs a module-owned test in its module build, as CI does
(`--unity` runs it in the full app). When moving a module, run both `bash bsh/tst.sh all --module <module>` and the
full-app list check; do not accept a missing test as a speedup.

Tests to minimize or repair gradually, keeping their assertions and antithesis intact:

- **Vodes:** `block_break_dispatch` and `block_break_streaming` belong with `block_break_damage` as manual world tests,
  but currently fail headlessly with repeated `zox_font_style is NULL` errors. Remove the incidental UI/font fixture
  dependency or identify the missing owning-module initialization; do not suppress the errors.
- **NPCs:** `npc_despawn` now runs in the isolated suite. `npc_attack_void` remains an app-level void fixture because
  `spawn_projectile` currently calls the shader-dependent `spawn_cube`, and combat also creates health-bar text. Separate
  those incidental UI/GPU resources from the combat data before moving it. `stream_npcs` currently stalls with pending
  NPC work headlessly; determine whether that work is rendering-dependent, then extract the spawn/despawn assertions.
- **Characters:** the arm reach, the arms in a step and the steady guard are checked on a bare skeleton:
  `skeleton_reach`, `skeleton_arms_step`, `skeleton_guard_steady` (`zox_tst_arm_skeleton_spawn`, a fixed dt where time matters). `guard_pitch` stays on the player in the void: its
  checks (the forearm in front of the camera, the lean) hold only for the generated body's proportions, the arm
  skeleton passes them with the lean off. `head_camera` and `skeleton_render` remain visual app tests.
- **Actions:** `held_block`, `held_item`, `held_view`, `eat_swing`, `drink_swing`, `castbar`, `bone_rebuild` and `mirror_hat` should
  reuse the held-item/body fixtures where possible instead of requiring the full game flow.
- **UI:** `hold_animation` now proves the isolated SDL/OpenGL fixture with the same eight checks used in the game host.
  Migrate `canvas_fade`, `shared_canvas_input`, `ui_mask` and `window_docks` only as focused follow-ups, keeping their
  assertions intact; this proof does not migrate the whole UI suite.
- **Items and world logic:** `item_sizes` and `bite_hitch` run in items' own build; `ground_removed` crashes there and
  `furniture_fillers`' breaks leave their fillers (multi block removal needs the app), so both stay app. Review `sky_day`
  and `chunk_mesh_faces` for direct model, block or chunk fixtures. Keep generation, save/reload and screenshot integration at app level unless
  the isolated check still exercises the same behavior.
- **Intentional app coverage:** SDL input/window tests, GPU restore/render tests, XR simulator flows, generated towns,
  cooperative scenarios and game tools are not unit-test candidates merely because their default metadata once said
  `headless`. Mark them `app` (or `game`) explicitly so the runner retains them.

## Stress, not perf

A test that loads the engine heavily (many chunks, block voxes, edits) and checks it holds (nothing lost, no dangling
links, no frame past a cap) is a stress test: `zox_tst_set_stress("name")`, run with `bash bsh/tst.sh stress`, kept out
of `tst.sh all` and CI. Keep a small fixed workload of it as a perf test (`zox_tst_set_perf`) to compare before and
after, sharing its code: `vode_edits_stress` and `perf_vode_edits` (items/tst/vode_edits_perf.c).

## Manual tests

A check too long or broad for every run (every direction by every move) is a [manual test](../engine/tests.md#manual-tests):
run by hand while working on what it covers, in no suite. A new test is always manual first, and moves to the automatic ones
once it's proved useful. One that takes 10 seconds or more stays manual: CI is to take under 10 minutes, to fit Codeberg's
runners (2026-12-25).

## Tools, not tests

A capture or recording to look at, with nothing it checks, is a [tool](../engine/tools.md), not a test. A screenshot test that
checks what it drew (glow_views, poly_views) is a test.

A test playing the whole game (towns, homes, a player walking) is slow and depends on what the world made: make it a
game test (`zox_tst_set_game`) with a minimal test for the case it found: `home_door_glow` the game test,
`dark_last_step` the test.
