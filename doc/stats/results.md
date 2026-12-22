# Test Results

The latest test times, by module, to compare against (refactors.md: optimize and reduce test times). Each run alone
(`bash bsh/tst.sh <name> --nobuild`, debug build, llvmpipe, deusmini), nothing else running. Times from
`tst/<folder>/<name>/<name>.log`: boot is start to `[tst] running` (~0.3s for every test), own is from there to the result.

## Faster fixtures (2026-12-04)

Debug builds on this machine's llvmpipe renderer. `stream_npcs` now uses a realm and movable streamer without a player and waits for active NPC chunks rather than fixed three-second steps. The respawn tests advance only the death-screen timer; sleeping regeneration has a direct multiplier test. `character_light` and `swing_motion` run on hand-built light data and a bare skeleton, and `vode_overlap` uses a streaming camera. `game_log` uses the menu canvas and advances its scheduled expiry and real fade system. `dig_light` uses a manual chunk and the shared CPU/GPU mesh-face helpers.

| Test | Before | After |
|---|---:|---:|
| stream_npcs | 57.4s | 6-9s, 5/5 at four cores |
| player_respawn | 33.0s | 19.3s |
| coop_respawn | 36.2s | 18.1s |
| bed_respawn | 39.3s | 22.2s |
| vode_overlap | 25.2s | 4.7s |
| character_light | 18.8s | first test frame, 6 checks |
| swing_motion | 18.1s | first test frame, 7 checks |
| game_log | 25.2s, failed | 0.7s, 6 checks |
| dig_light | 24.7s, failed | 5.7s, 3 checks |
| terrain_gpu_mesh | 52.8s | 1.8s, 4 checks |
| perf_terrain | 72.6s | 15.9s, two stream steps |
| perf_idle | 48.6s | 24.8s, 100 frames |
| terrain_meshing_view / underside | 26.6s / 26.3s | 0.8s / 1.2s, 3 checks each |
| terrain_meshing_depth5 | 158.6s | 0.4-5.0s, 3 checks, 3/3 repeats |
| landfill_refine | 89.8s | 0.43s, 4 checks |
| gpu_restore_game | 84.1s | 19.5s, 22 checks, 596 meshes restored |
| menu_flow | 43.7s | 33.7s, 38 checks |
| ui3_overlap | 35.5s | 18.4s, 4 checks |
| glow_relight | 32.9s | 19.1s, 6 checks |
| glow_views | 30.4s | 20.1s, 6 checks |
| lod_swap_borders | 27.0s | 21.8s, 30 checks, no seams or holes |
| perf_fly | 39.5s | 21.6s, 6 crossings |
| lod_refine_borders | 32.1s | 24.9s, 30 checks, no seams or holes |
| stream_unload | 30.4s | 7.9s, 4 checks |
| ui_leaks | 34.1s | 21.6s, 29 checks |

The terrain mesh fixtures pass on CPU and GPU meshing with the same nonblank-view assertions. `landfill_refine` uses the real landfill system on one coarse-then-fine chunk; injecting a stale voxel above its fine column height fails the check as intended. `split_screen` passes 58 checks using character and terrain state rather than its old 900-frame gameplay wait.

Regression checks: `chunk_mesh_commit` passes 28 checks and `stream_seams_atomic` 73, including 2088 transition-frame border checks with no stable hidden faces. The `chunk_mesh_flicker` game soak passes 9 checks with 0 stable hidden faces over 9111 borders. `gpu_restore_game` now waits for terrain and lighting to settle before its baseline and passes 22 checks with a 0.0 average-colour change after restoration.

## src/_ (2026-11-24)
36 tests, all pass. Every one but these is under 1s with its boot:

| Test | Own time | Notes |
|---|---|---|
| pipeline_syncs | 17.4s | waits for a player in the whole game: flecs counts merges only between active systems, so it needs npcs, towns and terrain running (the test level or menus would hide them) |
| flecs_event_scaling | 4.0s (was 10.8s) | 10000 events a frame timed over 8 frames, not 40; entities bulk spawned |
| flecs_wildcard_remove | 0.7s | |

## transforms, apps/sdl, colors, nodes, cameras (2026-11-24)
23 tests, all pass, all under 1s own time. sdl_vulkan_surface is vulkan only (`--vulkan --visible`).

| Test | Own time | Notes |
|---|---|---|
| sdl_window_mode, sdl_window_restore | 0.45s (was 1.9s) | each toggle waits for the window's mode, then 4 frames, not 30 frames |
| camera_viewport_spawn | 0.8s | |

## rendering, sounds, animations, textures, geometry, musics, ui (2026-11-24)
36 tests, all pass.

| Test | Own time | Notes |
|---|---|---|
| gpu_restore_game | 17.8s | the whole game's gpu objects restored (block voxes, npcs, towns): kept in the game, gpu_restore is the quick one |
| skeleton_render | 4.5s (was 13.6s) | in the void: the player's skeleton, no npcs to wait for |
| vox_instance_render | 7.1s | in the game: the void has no instanced renderers |
| terrain_render | 6.4s | the test level (a world of its own is in controllers, above rendering) |
| music_theme | 4.1s (was 7.0s) | the test mixer synthesizes a repeated note once; the realm song's notes are nearly all different |
| sound_balance, music_compose | 3.4s, 2.6s | mixing realm songs (few repeated notes) |
| text_order | 1.7s | |

## Every realm (2026-11-24)
Realm generation takes ~3.5s in a debug build, ~3s of it wave function collapse (the 4 chook and 4 pengu critter
models, one after another in an observer on the main thread, models/eve/wfc.c): every test with a game or the void
pays it. wfc.c is built -O2 in debug builds too now (3.2s to 2.6s); on threads it'd be a fraction (asked, bugs.md).

## WFC speed, perf_wfc (2026-12-12)
wfc_generate on a made up critter (src/models/wfc/tst/perf_wfc.c, the critters' rules), seeds 1 to 12, three runs within 1%:
318 ms in all. Boxes 10 wide (seeds 2, 5, 8, 11) took 65 to 81 ms each, the rest 3 to 5 ms: their feet, stretched to 3
cells from the source's 2, fit no patches, and all 24 tries with all of the feet contradicted. With 2 tries for that
stage (wfc_feet_tries: over 200 seeds every seed that fit made it on its first or second) they take 9 to 23 ms, the
same models: 88.5 ms in all. A realm's whole test (free_roam_pose) 6.98s to 6.53s.
- Features (2026-12-13): perf_wfc's source has a one voxel mark on one side now, boxes from smaller than the source
  (6 wide) up; every model must be wfc's (not the source stretched) and keep its eyes, beak and mark. Fixes, for any vox:
  mirrored models take the source's patches flipped too (a one sided feature fit no cell of the made half), each rare
  voxel gets its own feature cell (sampling skipped one voxel features), a feature cell takes its feature while it can,
  the most constrained feature first, features the box's rules rule out aren't asked for, and one lost 12 tries in a
  row is given up (made without it, still wfc). perf_wfc 341 ms, all kept.
- A realm's critters: the slow pengu (seed 335508, 12x16x11, a crest and side markings) 2.3s to 0.48s, the stretched
  source before, wfc now; other pengus 63 to 73 ms (112 to 129), chooks 15 to 21 ms (14 to 107). free_roam_pose 6.53s
  to 5.33s
In a realm the 8 critter variants run in parallel since a83681ac4 (2.5s to 2.1s at realm start); one pengu variant
(seed 335508, 12x16x11) took 2.1s of it, the others 14 to 160 ms.

## Meshing speed, perf_meshing (2026-11-25)
The cpu meshers on the same voxels every run (src/meshing/meshing3/tst/perf_meshing.c): ms a mesh, the fastest of 5
rounds, runs within 1% of each other. The baseline for doc/plans/chunks_refactor.md: each step's run compared to this.
Terrain is a chunk and its 6 neighbours at its lod, two ways: sides (SidesOctree then the mesh, the game's now) and
grid (sys/build_grid.c, faces by the gpu mesher's rule, the same faces checked). * its neighbours at full detail, a
lod border on every side (the worst case). Models are a 32³ ball, both walkers.

| Mesh | Faces | Debug sides | Debug grid | Release sides | Release grid |
|---|---|---|---|---|---|
| terrain 16³ | 1206 | 1.948 | 0.255 (7.7x) | 0.281 | 0.091 (3.1x) |
| terrain 8³ | 137 | 0.253 | 0.041 (6.1x) | 0.034 | 0.017 (1.9x) |
| terrain 4³ | 31 | 0.035 | 0.009 (3.9x) | 0.0047 | 0.0027 (1.7x) |
| terrain 2³ | 4 | 0.0045 | 0.0016 (2.9x) | 0.0006 | 0.0004 (1.5x) |
| terrain 1³ | 1 | 0.0005 | 0.0003 (1.5x) | 0.0001 | 0.0001 (1.1x) |
| terrain 8³ * | 202 | 0.267 | 0.096 (2.8x) | 0.036 | 0.025 (1.4x) |
| terrain 4³ * | 81 | 0.047 | 0.052 (0.9x) | 0.0070 | 0.0086 (0.8x) |

| A world, far 16 (6223 chunks: 16³ 315, 8³ 1036, 4³ 1708, 2³ 2492, 1³ 672) | Sides | Grid |
|---|---|---|
| meshed once, debug | 947.5ms | 142.7ms (6.6x) |
| meshed once, release | 132.8ms | 52.4ms (2.5x) |

| Model | Faces | Debug pyramid | Debug walk | Release pyramid | Release walk |
|---|---|---|---|---|---|
| 32³ | 10022 | 6.10 | 24.1 | 0.900 | 4.35 |
| 16³ | 5566 | 2.06 | 5.21 | 0.272 | 0.898 |
| 8³ | 1798 | 0.49 | 0.89 | 0.068 | 0.160 |

Models on the gpu (2026-11-26, release, `perf_meshing --release --gpu`, the 780M): prepare is the main thread's part
(grids, the count), write the dispatch waited for; the same faces as the cpu walk. Release cpu the same run: pyramid
0.912, 0.253, 0.060.

| Model | Faces | Prepare | Write | Total |
|---|---|---|---|---|
| 32³ | 10022 | 0.295 | 0.301 | 0.597 |
| 16³ | 5566 | 0.083 | 0.161 | 0.244 |
| 8³ | 1798 | 0.018 | 0.117 | 0.135 |

- merged (greedy, the same run): the cpu's pass alone 1.03, 0.44, 0.12 (9540, 4866, 1210 faces: the test ball's holes
  and 3 colours merge little, a humanoid 20% fewer); on the gpu 0.98 total, 0.65 of it the gpu's (0.33 unmerged)
- small models are latency bound when waited for (the game doesn't wait); software rendering's write is 2.5x slower
- a function used by both meshers changes how gcc compiles the cpu walk: `move_position` called from the gpu's face
  count made the pyramid 65% slower (0.91 to 1.51ms, release); the gpu's count has its own directions

- A textured chunk's sides (`build_sides_dig`) are 80 to 90% of its cpu cost: the grid replaces them (plan phase 2)
- 78% of a far 16 world's chunks are 4³ or smaller: the lower lods are most of the meshing
- The colored pyramid grid is 4 to 5 times the octree walk at full detail: the walk to keep is the grid's

## Grid meshing in the game, perf_terrain (2026-11-25)
`bash bsh/tst.sh perf_terrain --gpu` (far 8, debug, cpu meshing, the 780M), the grid (now) against `--sides_meshing`:

| | Sides | Grid |
|---|---|---|
| load settles | 11.12s | 6.82s |
| load fps average (1% low) | 23.1 (9.5) | 27.5 (9.6) |
| stream steps settle, average (slowest) | 8.60s (9.99s) | 7.01s (7.78s) |
| stream fps average (1% low) | 24.8 (13.8) | 33.0 (13.1) |
| stream frames under 30 fps | 683 of 936 | 311 of 921 |
| idle fps average (1% low) | 117.5 (102.3) | 119.8 (96.9) |

stream_seams (36910 borders, 7022 between lods), chunk_mesh_flicker, lod_light_flash: no seams, blanks or flashes
either way.

## WFC2 chicken head quality

Opt-in grid benchmark, using the generated human head and the chicken blueprint's region of `chicken.vox`.
The existing preview prepares the models and runs the benchmark before it starts the rendered comparison.
The timed section covers generation and patch learning for seeds 1 through 32 in each mode.

```sh
SDL_AUDIODRIVER=dummy zox_tst_wfc2_metrics=1 bash bsh/tst.sh chicken_head_views --release
```

Shape and donor similarity are occupancy intersection over union against each resampled input.
Retention is the fraction of rare donor colours visible on a surface. Placement is mean
normalised Manhattan distance between donor surface voxels of rare colours and matching
output voxels with at least one exposed face in the same direction. A missing feature contributes 1.
Connectivity is the fraction of voxels in the largest 26-connected piece. Roughness is
exposed voxel face count divided by occupied volume to the power of two thirds.
Compatibility is exact 2×3×2 material patch membership in either unchanged input, measured
at occupied voxels. Seams count differing face-neighbouring materials per occupied voxel.
Diversity is adjacent-seed voxel disagreement divided by pairwise occupied union.
The peak byte count covers the active wave, supports, queue, features and selected indices.
It excludes patch-library storage, temporary guides and rendering.

Baseline solver from `3d7ce59ea`. Quality averages are over successful outputs.

| Mode | Shape IoU | Donor IoU | Retention | Placement error | Connectivity | Roughness | Compatibility | Seams | Unique | Diversity |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Blend | .595 | .629 | .656 | .376 | 1.000 | 8.537 | .653 | .264 | 32 | .579 |
| Shaped | .901 | .354 | 1.000 | .049 | 1.000 | 8.001 | .330 | .255 | 21 | .053 |

| Mode | Models | Collapse attempts | Successful collapses | Retries | Fallback stages | Total ms | Peak wave bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Blend | 32/32 | 35 | 35 | 3 | 0 | 571.2 | 4,127,764 |
| Shaped | 32/32 | 32 | 32 | 0 | 0 | 374.0 | 2,261,452 |

### Experiments

- A sloped material boundary and surface transfer with 2×2×2 patches in both modes raised Blend retention to
  .865, but took 208 attempts, 10 fallback stages and 1,729 ms. The six rendered outputs included more landmarks,
  but the extra rejected collapses made this configuration unsuitable for Blend.
- Restoring Blend's 2×3×2 patches and prioritising rare guide colours gave 32 accepted collapses in 32 attempts.
  A soft positional penalty favours placements near those observed in the exemplars. The sloped boundary produces
  continuous material regions while the transferred landmarks deliberately introduce local colour changes.
- With Shaped's smaller patches, allowing every guide corner and edge to erode gave .087 seed disagreement
  and .911 shape IoU. Limiting erosion to cells with three or fewer solid face-neighbours recovered shape IoU
  to .930 with .068 disagreement, versus .053 at baseline.

For a front view of the same comparison, run the existing preview with `zox_tst_model_compare_angle=front`.
Its default view is oblique. Shaped occupies the top row and Blend the bottom row.

Requiring two solid neighbours for growth in Shaped raised shape IoU to .946 but reduced seed disagreement
to .040. The selected one-neighbour limit permits variation within a single face-connected surface layer
while keeping distant protrusions out. Both modes retained all measured rare colour classes and kept all
voxels in one 26-connected piece. The front and oblique renders show the main features with greater variety
in the Shaped silhouettes and smoother Blend regions. Extra landmarks and new transitions reduced exact
input-patch compatibility and raised the number of unlike-material faces. Shaped's area-normalised roughness
rose slightly despite limiting outward growth.

| Mode | Shape IoU | Donor IoU | Retention | Placement error | Connectivity | Roughness | Compatibility | Seams | Unique | Diversity |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Blend | .591 | .595 | 1.000 | .084 | 1.000 | 8.535 | .558 | .333 | 22 | .625 |
| Shaped | .930 | .370 | 1.000 | .048 | 1.000 | 8.038 | .296 | .283 | 32 | .068 |

| Mode | Models | Collapse attempts | Successful collapses | Retries | Fallback stages | Total ms | Peak wave bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Blend | 32/32 | 32 | 32 | 0 | 0 | 519.6 | 4,081,684 |
| Shaped | 32/32 | 32 | 32 | 0 | 0 | 155.6 | 908,268 |

### WFC2 depth consistency

The original depth-6 preview passed output-space dimensions into the human blueprint. Model nodes already
scale authoring coordinates from `nodegraph_max_depth` into the model depth. The preview applied that scale
twice, producing a clipped crown even on the human source. This was visible with outlines and greedy
meshing disabled. At extent 48 the clipped-input Blend reproduced the attached donor mass on seeds 23–25.
It had .396 target IoU, .220 outside-target volume, and a .195 donor-only mass, despite being one component.

The matched check below uses the corrected human blueprint, the same chicken region, and seeds 23–25.
The fixture supplies an extent of 12, 24, or 48 in output voxels at depths 4, 5, and 6 respectively,
which is 24 in authoring space every time. Each size uses the same model-view camera setup for before and after.

```sh
zox_tst_chicken_head_depth=6 zox_tst_chicken_head_extent=48 zox_tst_wfc2_depth_compare=1 \
zox_tst_wfc2_metrics=1 bash bsh/tst.sh chicken_head_views --unity --release --1080p --nooutlines
```

Set `zox_tst_wfc2_structure_baseline=1` to replay the same inputs with the original WFC2 rules.
The baseline Blend box is the mean of the input dimensions. The target-volume rule makes both output boxes
use the first input. Shape IoU uses the first input resampled to the respective box. Bounds are occupied
spans divided by the output box on X, Y, Z. The volume and connectivity averages use three successful
models per row. Components use face adjacency. Donor-only mass is the largest face-connected piece
that overlaps the normalised donor outside the intended shape, divided by output occupancy.

| Depth | Mode | Rule | Shape IoU | Occupied voxels | Normalised bounds | Largest piece | Components | Outside target | Donor-only mass |
| --- | --- | --- | ---: | ---: | --- | ---: | ---: | ---: | ---: |
| 4 | Blend | before | 0.589 | 409 | 0.900/1.000/0.917 | 1.000 | 1.00 | 0.135 | 0.134 |
| 4 | Blend | after | 0.994 | 544 | 0.818/1.000/1.000 | 1.000 | 1.00 | 0.006 | 0.002 |
| 4 | Shaped | before | 0.897 | 536 | 0.818/1.000/1.000 | 1.000 | 1.00 | 0.050 | 0.009 |
| 4 | Shaped | after | 0.994 | 544 | 0.818/1.000/1.000 | 1.000 | 1.00 | 0.006 | 0.002 |
| 5 | Blend | before | 0.525 | 1060 | 0.867/1.000/0.804 | 1.000 | 1.00 | 0.117 | 0.091 |
| 5 | Blend | after | 0.992 | 4050 | 0.864/1.000/0.955 | 1.000 | 1.00 | 0.008 | 0.002 |
| 5 | Shaped | before | 0.932 | 3962 | 0.894/1.000/1.000 | 1.000 | 1.00 | 0.029 | 0.011 |
| 5 | Shaped | after | 0.992 | 4050 | 0.864/1.000/0.955 | 1.000 | 1.00 | 0.008 | 0.002 |
| 6 | Blend | before | 0.521 | 5445 | 0.872/1.000/0.821 | 1.000 | 1.00 | 0.165 | 0.140 |
| 6 | Blend | after | 0.994 | 32649 | 0.886/1.000/0.955 | 1.000 | 1.00 | 0.006 | 0.003 |
| 6 | Shaped | before | 0.961 | 32111 | 0.909/1.000/0.970 | 0.999 | 2.00 | 0.015 | 0.006 |
| 6 | Shaped | after | 0.994 | 32649 | 0.886/1.000/0.955 | 1.000 | 1.00 | 0.006 | 0.003 |


All rows reported zero invalid palette indices. The target-volume rule keeps donor-owned bulk out of the
silhouette at every measured depth. The result retains all rare donor colours in this fixture.
The tests compare a full donor block against the constrained result and verify seeded equality from 8³
through 64³ output boxes. A separate run with three pinned islands checks that a relaxed result reports its fallback.

| Depth | Mode | Rule | Accepted | Attempts | Collapses | Fallback stages | Total ms | Peak wave MiB |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 4 | Blend | before | 3/3 | 4 | 3 | 0 | 373.7 | 9.76 |
| 4 | Blend | after | 3/3 | 3 | 3 | 0 | 107.7 | 4.78 |
| 4 | Shaped | before | 3/3 | 3 | 3 | 0 | 183.9 | 3.90 |
| 4 | Shaped | after | 3/3 | 3 | 3 | 0 | 92.0 | 4.03 |
| 5 | Blend | before | 3/3 | 3 | 3 | 0 | 1730.2 | 33.85 |
| 5 | Blend | after | 3/3 | 3 | 3 | 0 | 634.3 | 22.12 |
| 5 | Shaped | before | 3/3 | 3 | 3 | 0 | 3503.1 | 38.70 |
| 5 | Shaped | after | 3/3 | 3 | 3 | 0 | 1252.2 | 19.18 |
| 6 | Blend | before | 3/3 | 3 | 3 | 0 | 35396.0 | 242.67 |
| 6 | Blend | after | 3/3 | 3 | 3 | 0 | 835.8 | 22.36 |
| 6 | Shaped | before | 3/3 | 5 | 3 | 0 | 113337.7 | 345.24 |
| 6 | Shaped | after | 3/3 | 3 | 3 | 0 | 1267.1 | 19.69 |

These timings include learning and collapse and were collected while other render tests were active.
The wave memory estimate excludes patch libraries, the final voxel buffer and rendering. The target-volume
rule uses a bounded 2×2×2 patch lattice, then refines the original-resolution target surface from that guide.
The lattice and relief scale from grid dimensions and occupied bounds, so the rule applies at every depth.

## WFC submodule extraction

`bsh/stats/code.sh` counted 6,886 to 6,917 production lines and 3,002 to 3,005 test lines in
`models`. The dependency scan reported the same 41 candidate edges from `models`, and module
isolation passed. The system linter reported 620 systems, 358 observers, and zero problems in
both runs.

A before-and-after solver comparison matched all 24 fixed-input runs, including WFC2 Blend and
Shaped with and without the target-volume rule. It compared 675,724 bytes of voxel grids,
palettes, and solver counters, with target-volume fixtures at depths 4 through 6. The actual
chicken-head comparison BMPs also matched byte for byte at depths 4, 5, and 6. Depth 4 used
three seeds per mode. Depths 5 and 6 also passed with one seed per mode. At depth 5, the three-seed run failed its
Shaped variation assertion both before and after, and its comparison BMP matched.

The isolated models suite passed all 24 tests. `perf_wfc` passed all 36 checks with the same
per-seed voxel counts. The observed totals were 139.2 ms before and 142.7 ms after.
The WFC2 depth-4 benchmark generated all 32 seeds in each mode, with no fallbacks.

## WFC2 connected surface features

The target-volume benchmark used the same human-head and cropped chicken inputs, seeds 23–54,
and two modes at each depth. Before and after, every configuration completed 32 successful collapses
in 32 attempts with zero fallbacks. The old depth-5 outputs were identical because full-resolution
projection repainted individual donor voxels and consulted collapse only for longer outward rays.
The new projection transfers connected surface regions, varies their footprints and relief as units,
and reserves a bounded amount of space where raised features would otherwise be clipped.

Mean target overlap is occupancy IoU against the original shape. Geometry diversity is pairwise occupancy
difference over the occupied union. Colour diversity compares materials in mutually occupied cells.
Time is the sum over 32 generator calls. Peak wave is the solver workspace estimate in bytes.

| Depth | Mode | Unique grids | Unique silhouettes | Geometry diversity | Colour diversity | Target overlap | Time (ms) | Peak wave (bytes) |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 4 | Blend | 2 → 25 | 2 → 16 | 0.003 → 0.038 | 0.000 → 0.033 | 0.997 → 0.957 | 137.3 → 151.3 | 1088588 → 1119948 |
| 4 | Shaped | 2 → 25 | 2 → 16 | 0.003 → 0.038 | 0.000 → 0.033 | 0.997 → 0.957 | 118.4 → 136.3 | 914540 → 944332 |
| 5 | Blend | 1 → 29 | 1 → 27 | 0.000 → 0.006 | 0.000 → 0.003 | 0.994 → 0.823 | 3298.8 → 3523.0 | 21853606 → 20480278 |
| 5 | Shaped | 1 → 30 | 1 → 27 | 0.000 → 0.005 | 0.000 → 0.002 | 0.994 → 0.890 | 3047.7 → 2429.6 | 19023718 → 17088574 |
| 6 | Blend | 2 → 31 | 2 → 30 | 0.000 → 0.004 | 0.000 → 0.001 | 0.994 → 0.825 | 3398.0 → 3496.7 | 21583102 → 20750782 |
| 6 | Shaped | 2 → 29 | 2 → 28 | 0.000 → 0.003 | 0.000 → 0.001 | 0.994 → 0.848 | 3025.0 → 2842.7 | 18732406 → 17754430 |

Visible clusters were matched one-to-one by material and normalized centroid. Volume and proportions
compare normalized feature volume and bounding-box spans. Visibility is the exposed share of result
voxels. Placement error is normalized centroid distance, with a penalty for an unmatched feature.
The largest connected mass contained all occupied voxels in every configuration.

| Depth | Mode | Cluster retention | Volume similarity | Proportional similarity | Surface visibility | Placement error | Roughness |
|---|---|---:|---:|---:|---:|---:|---:|
| 4 | Blend | 1.000 → 1.000 | 0.427 → 0.510 | 0.659 → 0.679 | 1.000 → 0.982 | 0.050 → 0.059 | 8.058 → 7.951 |
| 4 | Shaped | 1.000 → 1.000 | 0.427 → 0.510 | 0.659 → 0.679 | 1.000 → 0.982 | 0.050 → 0.059 | 8.058 → 7.951 |
| 5 | Blend | 1.000 → 1.000 | 0.190 → 0.294 | 0.610 → 0.663 | 0.920 → 0.860 | 0.044 → 0.043 | 7.883 → 7.961 |
| 5 | Shaped | 1.000 → 1.000 | 0.190 → 0.217 | 0.610 → 0.622 | 0.920 → 0.864 | 0.044 → 0.040 | 7.883 → 8.016 |
| 6 | Blend | 1.000 → 1.000 | 0.105 → 0.181 | 0.615 → 0.528 | 0.852 → 0.772 | 0.044 → 0.048 | 7.893 → 8.015 |
| 6 | Shaped | 1.000 → 1.000 | 0.105 → 0.155 | 0.615 → 0.453 | 0.852 → 0.776 | 0.044 → 0.043 | 7.893 → 7.989 |

Room for the comb and beak cost some target overlap and exposed surface share at higher depths.
The front and oblique comparisons show clearer relief and fewer misplaced colour patches.
The eyes stay on the sides, as in the donor. The oblique views use seeds 23–25 and the front
views use seed 23. In a separate synthetic target, switching from 2×2×2 to 2×3×2 patches
produced the same 18 outputs and increased solver time from 1.76 to 3.02 seconds, so the compact
patches were retained.

A separate solver process with an ellipsoid target and the cropped chicken donor ran the same
depths, modes, and 32 seeds. Its peak resident memory was 17,956 KiB before and 18,080 KiB after.

The synthetic volume regression checks two separate visible clusters of the same material,
raised relief, and exclusion of a detached donor group. The combined assertion fails in both
modes against the old projection and passes in both modes with the new projection.

## Realm shape library

The Shapes module grew from 370 to 630 production lines and from 100 to 171 test lines.
`bsh/devops/module_deps.sh` reported the same direct dependencies on core and maths. The
isolated build has no Models or Textures dependency.

A realm now owns 23 named definitions, up from zero. Its two head blueprints use the same
cranium with separate fits. The icon blueprint uses one local circle where it previously
created two. The realm integration test checks that definitions exist before blueprint
construction and that linked composites resolve after the ECS spawn phase.

The `parts` fixture generated the same 12 body-part models and reported the same voxel
count for every part. Its observed time from test start through generated icons was
11.54 s before and 12.16 s after. Peak sampled process RSS was 411,160 KiB before
and 427,612 KiB after. These whole-fixture measurements include renderer work and concurrent
test load. In the same session, `perf_texture_graphs` passed before and after. Its observed
wall times were 2,788 ms and 661 ms under different load, so the timings do not establish a speedup.

The human-head, chicken donor and WFC2 composite rendered byte-identical comparison BMPs
at depths 4, 5 and 6. At each depth the fitted head also matched its saved and reloaded
model voxel for voxel. The shape tests count the occupied voxels of a half-subtracted
unit volume at those depths. In a separate test build, changing shared links to ownership
failed the Shape2 and Shape3 lifetime checks. Disabling subtraction failed all three
normalized occupancy checks. The production versions passed.

The first round of `end_game_cleanup` observed 14,182 live entities and 994.0 MB RSS
during play before the change, and 14,218 live entities and 1,005.9 MB RSS after it.
After that round, the counts were 5,574 and 5,578 entities. The app closed early on
both builds during the four-round test, so those figures describe one round only.
The focused realm test separately verifies that deleting one blueprint leaves the
library alive and deleting the realm removes its Shape2 and Shape3 definitions.


## Shape-constrained WFC

Before implementing constraint support, the chicken fixture rendered seeds 23–25 and
benchmarked seeds 23–54 in each mode at depths 4, 5 and 6. After implementation, the
same fixture exercised the head guide and the disconnected control with the same voxel
inputs. The disconnected screenshots matched the original baseline byte for byte.
All 192 runs per condition collapsed on their first attempt with zero fallbacks.

Overlap columns measure occupied-volume intersection over union against the realm
head geometry and the original voxel head. Geometry diversity compares pairwise
occupancy in the union. Colour diversity compares materials where both runs are solid.

| Depth | Mode | Guide overlap | Voxel-head overlap | Unique grids | Unique silhouettes | Geometry diversity | Colour diversity |
|---|---|---:|---:|---:|---:|---:|---:|
| 4 | Blend | 0.6865 → 0.7414 | 0.957 → 0.895 | 25 → 25 | 16 → 16 | 0.038 → 0.035 | 0.033 → 0.033 |
| 4 | Shaped | 0.6865 → 0.7414 | 0.957 → 0.895 | 25 → 25 | 16 → 16 | 0.038 → 0.035 | 0.033 → 0.033 |
| 5 | Blend | 0.7146 → 0.7403 | 0.823 → 0.825 | 29 → 28 | 27 → 26 | 0.006 → 0.005 | 0.003 → 0.003 |
| 5 | Shaped | 0.7242 → 0.7544 | 0.890 → 0.892 | 30 → 30 | 27 → 27 | 0.005 → 0.004 | 0.002 → 0.002 |
| 6 | Blend | 0.7366 → 0.7486 | 0.825 → 0.828 | 31 → 31 | 30 → 30 | 0.004 → 0.004 | 0.001 → 0.001 |
| 6 | Shaped | 0.7491 → 0.7609 | 0.848 → 0.850 | 29 → 29 | 28 → 28 | 0.003 → 0.003 | 0.001 → 0.001 |

Retention and placement use the same exposed-cluster match as the connected-feature benchmark.
All configurations retained every matched cluster and put all occupied voxels in one connected
mass. The guide smoothed the head while leaving the side eyes, raised comb and protruding
beak visible in the front and oblique comparisons. At depth 4, increased overlap with the
realm shape traded away some overlap with the voxel head.

| Depth | Mode | Feature volume similarity | Proportions | Visibility | Placement error | Surface roughness |
|---|---|---:|---:|---:|---:|---:|
| 4 | Blend | 0.510 → 0.443 | 0.679 → 0.699 | 0.982 → 0.972 | 0.059 → 0.063 | 7.951 → 7.527 |
| 4 | Shaped | 0.510 → 0.443 | 0.679 → 0.699 | 0.982 → 0.972 | 0.059 → 0.063 | 7.951 → 7.527 |
| 5 | Blend | 0.294 → 0.289 | 0.663 → 0.681 | 0.860 → 0.860 | 0.043 → 0.044 | 7.961 → 7.765 |
| 5 | Shaped | 0.217 → 0.281 | 0.622 → 0.683 | 0.864 → 0.865 | 0.040 → 0.043 | 8.016 → 7.785 |
| 6 | Blend | 0.181 → 0.181 | 0.528 → 0.540 | 0.772 → 0.772 | 0.048 → 0.049 | 8.015 → 7.878 |
| 6 | Shaped | 0.155 → 0.155 | 0.453 → 0.465 | 0.776 → 0.775 | 0.043 → 0.044 | 7.989 → 7.854 |

Times sum the 32 generator calls and exclude the fixture's mask rasterization. Peak wave
is the solver's allocated workspace estimate. The mask itself adds one byte per output voxel.
Observed process RSS includes the rendered test fixture and reflects the load during each run.

| Depth | Mode | Generation time (ms) | Peak wave (bytes) |
|---|---|---:|---:|
| 4 | Blend | 148.4 → 149.1 | 1119948 → 1154444 |
| 4 | Shaped | 130.6 → 128.8 | 944332 → 960012 |
| 5 | Blend | 2614.5 → 3201.7 | 20480278 → 23913598 |
| 5 | Shaped | 2222.6 → 2944.4 | 17088574 → 20750782 |
| 6 | Blend | 2846.5 → 4244.3 | 20750782 → 23393398 |
| 6 | Shaped | 2628.4 → 4395.6 | 17754430 → 20501086 |

Sampled peak process RSS was 386.0 → 383.9 MiB at depth 4, 428.0 → 456.8 MiB at depth 5, 382.9 → 403.0 MiB at depth 6.

The chicken uses one soft Guide input, so there were no hard-constraint violations to count
in those runs. The second fixture instead pairs a full block with a smaller striped donor.
With Contain, Exclude and Fill active, both WFC2 modes generated the required shell with no
solid voxels outside the permitted region or inside the cavity. The same test checks
single-input WFC, conflicts rejected at zero attempts, exact mask volumes at depths 4–6,
and unchanged shared-shape bounds after the runs. Disabling the masks in a separate
build failed the hard-output assertions for all three generator variants.


A separate single-input WFC run used the same 32 seeds on the 16³ shell fixture.
All 32 runs succeeded on their first attempt in both conditions. The unrestricted
runs produced 32 unique grids with mean overlap 0.0144 and 17,908 cells differing
from the requested shell across the runs. Requiring every shell cell and blocking
the others produced one exact grid with zero deviations. Both reserved 1,576,964
bytes of wave workspace. Observed solver CPU time was 4,430 ms and 468 ms,
respectively. The second case has a fully specified occupancy mask.
