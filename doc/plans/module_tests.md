# Module tests

Every module's tests made minimal, deterministic, fast and reliable, without losing coverage: a pure unit test where
no ECS is needed, a minimal fixture over the App, explicit data over generated worlds, conditions over waits, each test
in the lowest module that owns what it checks ([coding_standards.md](../engine/coding_standards.md), Test Placement). Each
refactored test is proven able to fail (antithesis: the behaviour broken, the test fails for that reason, restored).
How: [howto/tests.md](../howto/tests.md), [engine/tests.md](../engine/tests.md). The plan this serves: [tests.md](tests.md).

Modules in dependency order (src/modules.c). Tests, headless and app are the registry's (`bash bsh/tst.sh list`,
2026-12-11); seconds is CI's wall time for those tests (GitHub run 48596599525, 2026-12-10, at 71a8c0015; else the 2026-12-05 run in [tests.md](../stats/tests.md)), tests
newer than that run uncounted. Status: **done** audited and refined, **-** not yet. A module without tests is audited for
what it lacks.

| Module | Tests | Headless | App | Seconds before | Status | Notes |
|---|---:|---:|---:|---:|---|---|
| _ | 24 | 24 | 0 | 19.7 | done | all headless (~0.5s each); flecs_event_scaling/costs are benchmarks with correctness checks, kept; suite 24/24 (2026-12-11) |
| maths | 5 | 5 | 0 | 2.2 | done | pure unit tests, headless, no waits; suite 5/5 |
| achievements | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| clans | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| classes | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| collections | 18 | 18 | 0 | 9.0 | done | pure unit tests, headless; suite 18/18 |
| farming | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| genetics | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| graphics | 0 | 0 | 0 | 0.0 | done | new image_files (headless, pure, no frames): a 5x3 bmp (rows padded) saved and loaded back byte for byte; the png writer read back: chunk crcs (IEND AE426082), IHDR, its stored deflate blocks unpacked to filter bytes and pixels, adler32. Antithesis: bmp rows unpadded fails "the bmp didn't load back". Writes to tst.sh's zox_tst_dir (zox_tst_path is saves', above) |
| jobs | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| lores | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| names | 0 | 0 | 0 | 0.0 | done | +2 headless: names_generate (1000 seeds: stable, 2-4 syllables, capitalised, made of syllables, varied, null refused), names_system (the system names a seeded entity) |
| nodes | 5 | 5 | 0 | 5.3 | done | node_graphs: a 4-frame floor before each stage dropped, it waits on the node reached (60-frame cap kept); antithesis: NextNodeLink ignored fails "the next node link didn't choose d"; suite 5/5 |
| pets | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| races | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| screens | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| settings | 0 | 0 | 0 | 0.0 | done | +1 headless: settings_args (/set and /toggle: float, byte, slider bounds, parse errors, unknown, unsupported; the terminal ui stays huds terminal_args). Its other tests (settings_persist/spawn/drag/load/restart/apply) sit in npcs: placement for the npcs audit. fun/ is commented out (zoxs_* registry, limits unused): refactors candidate |
| shapes | 1 | 1 | 0 | 0.6 | done | headless unit fixture, no waits; suite 1/1 |
| space | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| terminals | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| transforms | 6 | 6 | 0 | 3.7 | done | minimal ECS fixtures, headless; suite 6/6 |
| turrets | 0 | 0 | 0 | 0.0 | done | audited: components or prefab stubs only (11-57 lines), nothing to test |
| inputs | 1 | 1 | 0 | 0.0 | done | headless, no waits; suite 1/1 |
| networking | 11 | 11 | 0 | 7.7 | done | 11 headless, no fixed waits (the two-process network_pair stays in the game suite); suite 11/11 |
| saves | 2 | 2 | 0 | 1.1 | done | headless, files under the test dir; suite 2/2 |
| slots | 1 | 1 | 0 | 0.0 | done | headless; suite 1/1 |
| realms | 0 | 0 | 0 | 0.0 | done | no logic of its own (generate stage defines, the realm prefab): its stages are tested where they run (games, biomes) |
| sounds | 9 | 8 | 1 | 8.5 | done | Kimi: 8 headless, sound_wav_decode app-hosted (SDL wav loader); suite 9/9; verified_modules |
| apps | 9 | 1 | 8 | 11.1 | done | opted in (verified_modules): an app fixture (apps/sdl/tst/fixture.c: pathing, sdl, the window and its gpu context; rendering's builds on it) runs all 9 in apps' own build, ~0.6s each; sdl_touch spawns its touchscreen (players' in a game); sdl_hdr_events ran nowhere (registered headless, sdl only in a rendered build), now app; sdl_alt_tab capped (120 frames, it hung to its 120s timeout). Antitheses below; suite 9/9 |
| games | 1 | 1 | 0 | 0.6 | done | headless; suite 1/1 |
| colors | 1 | 1 | 0 | 0.6 | done | headless; suite 1/1 |
| musics | 6 | 6 | 0 | 22.3 | done | music_plays headless (own holder, 33ms); antithesis recorded below; suite 6/6 |
| platforms | 1 | 1 | 0 | 0.6 | done | headless; suite 1/1 |
| cameras | 8 | 8 | 0 | 4.8 | done | 8 headless (modes, viewports, xr); suite 8/8; camera_downscale moved in from players (antitheses: downscale ignored, resize not applied); suite 9/9 |
| players | 2 | 0 | 2 | 3.2 | done | no tests left: camera_downscale's checks were all cameras code (spawn_viewport_camera, viewport_resize_event, RenderCamera from cameras' prefab), it's headless in cameras on a bare app (1.60s game to 0.64s, +a screen camera and a grid cell); camera_split_screen duplicated huds' split_screen menu checks and the coop fixtures' --splitscreen boot, removed |
| raycasts | 0 | 0 | 0 | 0.0 | done | new camera_rays (headless, 3 bare cameras, 1 frame, 0.6s): ray points at its look target from its near plane's middle; frustum edge is half the fov off. Antithesis: ray from (0.5, 0.45) fails all 3 cameras |
| rendering | 9 | 2 | 7 | 66.7 | done | opted in (verified_modules): a renderer fixture (tst/fixture.c: an sdl app, gpu context, shaders; ui's fixture builds on it) runs gpu_links, gpu_restore_pending, shader_requests and mesh_colors_wait in rendering's own build, 0.62s each; gpu_restore stays full-app (the menu's whole gpu state), settles on its gpu counts (1.6s to 0.6s); vox_instance_render spawns its own quad, instance and camera, in rendering's own build (18s in CI to 0.63s; antithesis: the draw skipped fails 'no vox instances drawn'); mesh_colors_wait boots the renderer fixture too (it ran with no gpu context before); gpu_restore_android a game test, now listed as one; suite 7/7 |
| animations | 5 | 5 | 0 | 3.2 | done | 5 headless; tween_end keeps 3 frames after its tweens end (a settle window: it checks exactly one completion event each); suite 5/5 |
| textures | 7 | 7 | 0 | 4.6 | done | 7 headless; suite 7/7; texture_restore (new, app, opted in): a known 4x4 texture read back after a gpu dispose and restore, the hole gpu_restore had; antitheses: textures' restore observer off fails 'remade, never refilled', rendering not remaking the link fails 'it has no gpu texture'; suite 8/8 |
| blocks | 1 | 1 | 0 | 0.0 | done | headless; suite 1/1 |
| geometry | 7 | 3 | 4 | 6.6 | done | opted in: camera_filter (2.65s in CI to 0.66s), render_smoke and lines_render boot the renderer fixture in geometry's own build, each with its own camera; camera_filter with post processing off as render_smoke (no ui in a module build to show render textures); antitheses: CameraFilter ignored fails at the filtered views' cubes, lines never drawn fails 'drew [0] lines'; lines2_render stays full-app (its ui line needs a canvas, ui is above); all pass in the full app too; suite 6/6 |
| chunks | 17 | 11 | 6 | 41.3 | done | opted in: gpu_mesh, gpu_mesh_grow, gpu_mesh_uvs, gpu_mesh_materials and gpu_vox_colors boot the renderer fixture in chunks' own build (a compute gl context, no game; 0.7s each, gpu_mesh 1.3s); icon_bake stays full-app for now (a realm's items' models, models is above: moves there with a one-model fixture); found on the way: test setups ran before --background was read (the fixture's window came up in the foreground, its compute 5s a test), now after every argument; suite 16/16; 2026-12-12: block_table_save, a headless twin of towns' game test block_table (a bare realm) |
| neurals | 2 | 2 | 0 | 1.3 | done | neural_reward, neural_avoidance already minimal: pure brain maths once its prefabs exist, 1.3s for both |
| ui | 61 | 13 | 48 | 111.5 | done | opted in (verified_modules): 58 in ui's own build (14 headless, 44 app), 0.6-2.4s each (ui_scale 3s, its pops' time cap); the ui fixture's devices were disabled (a bare player, no device_switch_system): every pointer test hit nothing, 15 of them, now enabled; its player gets a keyboard, touchscreen, tooltip and (zox_tst_ui_screen_setup) a game camera to a render texture as a game's; zox_tst_ui_set_app gives an app test with no setup the fixture. Full app (zox_tst_set_full): hdr_target/bloom/viewport_bloom (clamped targets in ui's build), lit_mesh (sun above ui), post_processing toggles (direct draw blank). canvas_fade headless; text_order, ui_scale on the menus, not a game. Antitheses below; suite 58/58 |
| weathers | 0 | 0 | 0 | 0.0 | done | sky_blend moved down from controllers (app, world setup, shaders, wall-clock 2.5s tween, 3.18s) to a bare skybox and fog camera, headless, 0.61s: exact quarter blend, clamp, tween wiring and restart, its end by moving the tween's start back (tween timing is animations'). Antitheses: no fog, no clamp, restart stacking a tween: each fails |
| lights | 27 | 18 | 9 | 36.0 | done | opted in (verified_modules): 13 app tests boot the renderer fixture in lights' own build, ~0.6s each (block_sides, chunk_uvs, glow_view, water_light 6.8-7.9s in CI); gpu_compute_minimal, gpu_mesh_minimal, gpu_liquid_minimal passed with 0 checks headless (no gpu), now app and wait on a compute context (gpu_lod_borders, gpu_lod_depths ran half their checks: 5 to 11, 3 to 12); glow_view was vacuous (the fixture's glow stone had no BlockGlow, a white tile: its pixel checks passed on white), now a glow stone beside a plain block, drawn brighter; shared views helpers (zox_tst_views_setup/app_ready/only); gpu_light_stress a 6s measurement, kept; suite 26/26 |
| models | 16 | 10 | 6 | 64.4 | done | opted in (verified_modules): model_views, instance_views, slime_view, gpu_mesh_views, vox_import boot the renderer fixture in models' own build (lights' views helpers); model_views and instance_views look at a model of their own (a two coloured ball), not a generated realm (11.6s and 9.7s in CI to ~0.7s; a realm's model still with zox_tst_model or zox_tst_seed, bsh/tools/model.sh); model_shapes checks zoxel's generated content (body parts, cookie): moved to gam/zoxel/tst/models, its 30 frames for the rest of the models left; gpu_mesh_views a 6s measurement, kept; suite 15/15 |
| physics | 23 | 23 | 0 | 17.1 | done | physics_long_frame headless, cap check made real; antithesis recorded below; suite 23/23 |
| plots | 0 | 0 | 0 | 0.0 | done | new plot_lines (headless, bare samples, plot and lines, 2 frames, 0.6s): samples shift, limits (lowest, twice the highest), line heights. Found and fixed: plot_limit_system's else-if never raised the max for a sample that lowered the min (falling samples: max -199998); the profiler's frame samples started as malloc garbage (the editor's graph read it). Antitheses: push at the front, heights not from min: each fails |
| regions | 3 | 3 | 0 | 23.5 | done | 3 headless, already minimal (explicit seeds, a bare parent, no world): region_zones' 22s in the stats was its old full-app host (no setup autostarts a game), 0.63s in its own build; suite 3/3 |
| streaming | 4 | 4 | 0 | 2.6 | done | 4 headless; suite 4/4 |
| bones | 1 | 1 | 0 | 0.6 | done | 1 -> 4 tests (punch_motion, swing_motion, place_glance moved down from characters onto the arm skeleton fixture), each ~2ms; antithesis below; suite 4/4; 2026-12-12: skeleton_reach, skeleton_arms_step, skeleton_guard_steady, headless twins of characters' game tests (records under characters) |
| particles | 9 | 8 | 1 | 11.6 | done | opted in (verified_modules): particle_glow boots the renderer fixture in particles' own build (a camera of its own, no post processing, as render_smoke; the full app keeps the menu camera and bloom view), and waits on 24 living particles, not 40 frames; suite 9/9 isolated |
| tunks | 0 | 0 | 0 | 0.0 | done | new tunk_map_colors (headless, a hand built 2 chunk stack, no frames, 0.61s): top block per column shaded by height, empty black, not made while generating, made once. Antitheses: searching from the bottom, made while generating, chunk height ignored: each fails. Streaming systems (tunk_end, tunk2_death, which returns at once) are terrains' and run in its tests |
| vrays | 1 | 1 | 0 | 0.6 | done | raycast_stability already minimal: headless, pure raycasts, 0.6s |
| biomes | 2 | 2 | 0 | 12.3 | done | both pure (no ECS). biome_map 11.74s to 0.6s: its second climates were made per column (360000 times), now once, the same check (every column's biome from separately made climates). Antithesis: climates varying per call fails (columns differ). biome_heights already 0.58s |
| dialogues | 2 | 1 | 1 | 1.6 | done | dialogue_resize could not fail (antithesis: no rewrap on resize passed): the fixture window shows two lines, its line's long words cut the same at any width, and it was wrapped before the window laid out (5 columns). Now short words, wrapped to the laid out window first, checked equal to the line wrapped to its new box (120 frame cap). That found the bug it was for, in the full game: dialogue_ui_layout_event set the text's LayoutSize, deferred in an observer, then wrapped to the old one: fixed, dialogue_text_wrap takes the box (text_columns_in, text_rows_in). Antithesis: no rewrap fails "the line isn't wrapped to its [5] column box". Its 4 frame wait is the window laid out. voice_sounds pure; suite 2/2, full app passes |
| sky | 4 | 2 | 2 | 37.5 | done | new cloud_field (app: its clouds need the cloud shader's material; bare listener, terrain, realm, no level, 0.6s): count, height, around the listener, same seed same clouds, drift along the wind each frame (its deltas capped, so direction and a frame's most), wrapping. Antitheses: wind on x only, no wrap, unseeded: each fails. sky_clouds a dev tool now (the picture over a real level), cloud_field sees the clouds looking up, sky_day (1.05s). day_night, cloud_cleanup headless |
| terrains | 82 | 35 | 47 | 300.0 | done | opted in (verified_modules): 24 app tests in terrains' own build on the renderer fixture (zox_tst_renderer_set_app: its default setup in a module build), ~0.6-1.2s each (water_flow 7s, its flow steps by the clock; CI full app: place_mesh 16.7s, sealed_dark 16.8s, water_block 15.7s), the same check counts as the full app; the gpu meshing and smoke tests were registered only outside the module build, now in it; poly_views on the ui fixture's screen camera; tilemap on the air chunk fixture (a whole game before, 11.6s in CI, 0.6s, its probe system gone); two_streamers and coop_streamers step their streamers a chunk at a time, each step streamed, not 6s of wall clock motion (2.4s and 2.5s local). Full app (zox_tst_set_full): tables_stream stalls in its module build because nothing generates its streamed land (heights, above terrains: 27 chunks generating), as two_streamers, coop_streamers, stream_unload, lod_flyby, lighting_disabled, perf_terrain; glow_views, lamp_views (the menu camera's post pass; the ui fixture's screen camera drew no chunks; the lamp model is vodes'); terrain_render (the level). Antitheses below; suite 59/59; lod_border_light (2026-12-12, headless on the chunk3 parent, 0.5s): a wall beside a chunk a depth coarser, that air lit by hand (dark under its middle), the wall's faces against the air in front as the tst helpers read it: game test town_light's "faces round homes brighter than the light in front of them" was zox_tst_light_at reading a coarse chunk at its own depth with a full detail position (another cell), the meshes were right; 256 of 256 faces over before the helper fix |
| characters | 12 | 7 | 5 | 192.8 | done | arm_reach (21.6s in CI), arms_in_step (40.3s) and guard_steady (19.5s local) have headless twins in bones on the arm skeleton (skeleton_reach, skeleton_arms_step, skeleton_guard_steady), ms each; the game copies stay in gam/zoxel/tst/characters for now (a fixed dt where time matters: guard_steady at 10fps, where the old judder shows); footsteps walks till its 2 footsteps (3.9s to 1.6s), swim waits on its top and on the shore (10.9s to 4.6s); antitheses below. Still app: guard_pitch (its checks need the generated body's proportions), head_camera, skeleton_render (visual); feet_planted, realm_pause game tests; suite 7/7 |
| heights | 2 | 2 | 0 | 0.5 | done | landfill_refine, landfill_priority already minimal: one real realm, tunk and chunk, no world generation (zox_tst_world_setup only turns players off), 0.5s |
| combat | 0 | 0 | 0 | 0.0 | done | new combat_states, death_cleanup (headless, bare entities, timestamps set back not waited, 0.62s each): battle and back to peace frame by frame, the dead deleted after 2s with their camera kept. Antitheses: never leaving battle, camera not unparented, cleanup at once: each fails |
| markers | 0 | 0 | 0 | 0.0 | done | one spawn wrapper (spawn_marker, a label3): covered by npcs' quest_marker |
| vegetation | 4 | 3 | 1 | 35.1 | done | vegetation_chunks 32.03s (a generated world near the player, moving it to find a tree, the seed fixed) to 0.63s headless: one real realm, biome blocks, terrain, hand set tunk maps and 2 stacked chunks run through the real vegetation_chunk3_system: a crossing tree's wood and leaves, weeds, flowers, dirt and low ground, both chunks on to towns. Antitheses: upper chunk skipped, no soil, soil under trees: each fails. Its world generation is covered by terrains' own tests. trees, cover, across already pure |
| mountains | 1 | 1 | 0 | 0.5 | done | mountain_vegetation already minimal: headless, ready at once, 0.5s |
| projectiles | 0 | 0 | 0 | 0.0 | done | spawn_projectile only (its flight and hits are skills'): covered by skills' plague and npcs' npc_attacks |
| towns | 19 | 7 | 12 | 184.4 | done | town_maps (44.9s in CI), town_maps_empty (43.9s), town_homes (37.5s) have headless twins on the town fixture (town_fixture_maps, town_fixture_empty, town_fixture_homes) (a world of its own, hand made regions and tunks, the real towns, homes, roads and map systems; no player), 0.03-0.08s each; block_table (39.4s) has a twin in chunks, block_table_save, on a bare realm, also remapping a saved chunk; the game copies stay in gam/zoxel/tst/towns for now; antitheses below. Still app: sea_level (a generated coast), aesthetic_town/particles (captures); its game tests unchanged, home_glow still flaky; suite 7/7 |
| huds | 41 | 2 | 39 | 416.9 | done | opted in (verified_modules): 24 app tests in huds' own build on a huds fixture (huds/tst/fixture.c, zox_tst_huds_set_app: the renderer fixture's app, a game, its devices, players and screen, the start menu on the game's boot state, as a game boots), 0.6-6s each alone; crosshair_scale headless (its tweens run by hand). Full app: exit_game, split_screen (zox_tst_set_full: a game played, a level); menu_flow, end_game_cleanup, split_screen_game game tools. Mouse holds (4 frames a press or release) now wait on the input taken in (zox_tst_mouse_taken, ui/tst/helpers.c: pointer at the point, button settled this frame and the last), wheel notches on the wheel back to none (zox_tst_mouse_notch), the start menu clicked once it's up (zox_tst_mouse_click_start); ui_leaks' 5 frames a step, realm_name_input's 35, tooltips' rests, tooltip_blink's 10, navigator_grid's frame script (f == 20..90), load_games' 5: their states. Antitheses below; suite 26/26. Left: split_screen's settle and pad frames, exit_game's 30 (its point), game_log's caps |
| editor | 18 | 0 | 18 | 45.8 | done | opted in: 17 in editor's own build on the ui fixture (0.6-1.2s each, editor ~3s; 24.7s for the 17), editor_realm full app (a game's realm); 7 tests had no setup (booted a whole game in the full app), all on the menus now; editor: 10 frames before every stage dropped, the main menu no longer needed (the fixture's canvas); title_icon's 20 frame floor is its title settled. Antitheses below; suite 17/17 |
| maps | 1 | 1 | 0 | 0.6 | done | map_pixel already minimal: headless, hand filled tunk colours, condition waits only, 0.6s; new map_markers (headless, bare map, view and 4 markers, 0.63s): east, north as flipped, off the map on its edge (level and diagonal), facing. Antitheses: flip ignored, no edge, block scale ignored: each fails. New menu_map (game test big_map's checks, 2026-12-19, below). |
| stats | 6 | 1 | 5 | 169.4 | done | window_toggle (36.4s, a level, 1s waits) moved to ui on its fixture (0.7s, waits on scale and deletion). statbars_hide: its bars' idle moved back once, not waited (5s); 16s, the rest the level (antithesis: never hiding fails, its first check). Still app, game flow over a real player: id_window (its mug shot rendered), player_respawn, coop_respawn (death fast-forwarded already, the time is the level), stat_icon_overlays. sleep_regen headless |
| items | 8 | 4 | 4 | 71.1 | done | item_sizes' 1s steady is its meshes' vertices held 3 frames, it and bite_hitch run in items' own build (headless); antitheses below. Still app: all_items (the generated realm's items), furniture_place (draws), ground_removed (crashes in items' own build), furniture_fillers (its breaks leave fillers there); suite 4/4. all_items, item_names moved here headless (2026-12-19, below). |
| skills | 2 | 2 | 0 | 46.1 | done | punch_wind_up headless on the arm skeleton (45s -> 3.4s); antithesis recorded below; suite 2/2. Open: swings on wall clock |
| crafting | 0 | 0 | 0 | 0.0 | done | a prefab and spawn_player_menu_crafting, which nothing calls (dead, to remove or wire up) |
| parts | 13 | 3 | 10 | 156.2 | done | parts (2026-12-12): its probe collected every BodyPart item it saw, characters' copies too, so it checked however many had spawned (87, 172 or 257 checks; a stall at [0/0] under load): now the realm's own body part items once it has generated (12, 62 checks every run), the probe system gone; antithesis: models not processed fails "has no voxels", "has no pixels"; 12/12 under 6-way load. parts_tabs (menus, conditions, 1.8s); parts_tabs (menus, conditions, 1.8s); its 8 game tests are body views and poses (visual tools, out of the suite); 3 headless pure; suite 3/3 |
| vodes | 29 | 3 | 26 | 211.2 | done | own tests on fixtures already (air chunk, menus), suite passes; its player tests are gam/zoxel/tst's (left there for now), ~2.4s faster each by the spawn settle. door_rays on the air chunk (2026-12-12: 1.3s, no player or streaming; antithesis: a filler's offset ignored fails "[6] rays at the door found its neighbour"); doors still a ready idea in Records. Left: block_break (wall clock phases), block_activate |
| actions | 11 | 3 | 8 | 166.0 | done | own tests headless, suite passes; its player tests are gam/zoxel/tst's (left there for now): held_item, held_block in the void (9s) a ready idea; castbar, eat_swing, mirror_hat, place_hit need a body with items and an actionbar below controllers |
| dungeons | 0 | 0 | 0 | 0.0 | done | new dungeons_spawn (headless, bare regions, 2 frames, 0.62s; full build too): count within its seed's, no overlaps, same layout shifted with the region, avoids a placed town, finished regions untouched. Antitheses: ignoring placed zones, seeding by place, no state gate: each fails. dungeon_block_system (walls, needs chunks and zox_rand) untested: nothing spawns DungeonWallType entities. Game dungeon_view already a tool (its checks are here). |
| ai | 0 | 0 | 0 | 0.0 | done | new npc_behaviours (headless, 6 bare npcs and an attacker, 3 frames, 0.61s; full build twice): battle to attack or flee (hurt, coward), peace back to default (follow kept), speeds, first swing after observing, idle still, flee 4 away level from its attacker. Antitheses: hurt ignored, fleeing towards, peace keeps attacking: each fails. Sight, aggro, attack and movement need bodies and are npcs' (monster_sight, npc_attacks) |
| pickups | 2 | 2 | 0 | 32.6 | done | pickup_pop headless (32s -> ms), listener checks moved to huds split_screen; antithesis below; suite 2/2. Game test dropped_vox_item moved here (2026-12-19, below). |
| quests | 3 | 1 | 2 | 33.3 | done | quest_tracking 22.16s (a level, a player, frame waits) to 0.62s headless: bare realm quests, character, player, canvas tracker, same checks. Antitheses: old quest keeps the tracker, untrack keeps the text, tracker not linked: each fails. Still app: quest_log_tracked (10.6s, opens the real quest log menu and finds its icon: a menus integration test). quest_log_tracked, quest_log_new moved here on the ui fixture (2026-12-19, below). |
| controllers | 44 | 4 | 40 | 549.0 | done | zox_tst_player_spawn_ready settles on playing, standing and its body drawn, not 3s (~0.6s, the 3s its cap: ~100 tests); action_wheel, gamepad_reconnect_keyboard, player_states, pipeline_syncs, music_crossfade, coop_continue on the test level, not the whole game (34s to 15s, 43s to 23s); the level applied in the setup; gpu_restore_game waits on the vignette easing in (found by the settle: "[33.0]" changed). 133 tests checked on one build |
| npcs | 44 | 6 | 38 | 605.9 | done | region_population headless (a bare region and towns, 18.5s to 0.08s, more checks); npc_leash, npc_flee_hurt end on their state (simulated seconds the cap). Antitheses: towns ignored fails "town [0]'s column is [40], not full", no leash turn fails "didn't head home", flee health 0 fails "not fleeing". stream_npcs (2026-12-12): under load an npc whose chunk unloaded under it lost its ChunkLink and was kept, frozen, till its home unloaded (9 of 12 failed): npc_despawn_system now despawns a home's npc with no chunk loaded where it stands; 18/18 under 6-way load. The rest need generated characters and a body (app) |
| debug | 5 | 0 | 5 | 41.8 | done | coop_map_markers 38.68s to 19s (alone): where markers go moved to maps' map_markers, it keeps that each coop minimap marks the other (map_initialize_system, a real coop game: app). Antithesis: no markers spawned stalls on them. visual_tests, gizmo_settings use the ui fixture (1.6s); split_screen_huds, coop_map_markers_flight are game tools |
| xr | 23 | 2 | 21 | 159.4 | done | sim tests on the level and the spawn settle; xr_sim_setup unmarks --tiny before the level (applied in setup now). Left: xr_menu's fixed frames before its screenshots (nothing checks them) |
| timing | 3 | 3 | 0 | 0.0 | done | out of core (2026-12-12), +3 headless: clock_chain (a realm, terrain and thing clock linked at 1, 0.5, 2: each moves by the scales up its chain, all stop when the realm's scale is 0), destroy_in_time (a 0.05s life ends, 0 and 60s stay), timer_tick (ticks twice, after its rate). Progress on clock time, lives and timers, not frames. Antitheses: the chain ignored fails "the terrain's clock [0.5585] isn't half its realm's [0.8292]"; lives not counting down times out waiting for "the short life to end" |
| events | 1 | 1 | 0 | 0.0 | done | out of core (2026-12-12), +1 headless: delayed_events (delay_event and delay_event2 called once each after 0.05s with their own inputs, their entities gone after, a 60s one not called). Antithesis: the event entity never deleted fails "the one input call was made [6] times, not once" |
| caves | 0 | 0 | 0 | 0.0 | done | audited: an empty module stub (7 lines), nothing to test |
| steam | 0 | 0 | 0 | 0.0 | done | audited: an empty file, nothing to test |
| tests | 0 | 0 | 0 | 0.0 | done | audited: a 1 line stub, nothing to test |
| voxes | 0 | 0 | 0 | 0.0 | done | audited: its one test file (tst/test_voxes.c) is commented out (a key press load of chunks), nothing registered |

A module with app tests is done when its isolated rendered suite passes too: it joins `verified_modules` (bsh/tst.sh).
Once every such module is in it the list goes: the runner builds a module's rendered binary whenever its tests mark
one `app` (zox_tst_set_app), and the full-app shards keep only game-flow tests (`zox_tst_set_game`).

For each app test, ask of every assertion whether it needs the host or the test only uses it: a test that boots the
game for a camera, an app or a menu its checks don't depend on spawns those directly in the lowest module instead.

Each module's audit also reviews its fixed waits: a count of frames or a wall-clock duration a test waits out rather than
a state it waits on (399 such lines in tst/ folders on 2026-12-11, most in vodes 63, controllers 51, npcs 47, terrains
38, huds 35, ui 26; a cap after a condition is fine). Deterministic first: wait on the state checked, and time by
controlled simulation time where the system can take it.

## Records

Per module: times before and after, what moved, what still needs the App and why, antithesis results.

### apps

- before: 8 app tests in the full app (CI 11.1s together, ~1.4s each: the game's boot), sdl_hdr_events registered
  headless but only compiled with sdl, so in no suite (a module's headless build has no sdl; the full app's shards
  leave module-owned headless tests out). Not opted in: in its own build every sdl test waited for main_app forever
- after: apps/sdl/tst/fixture.c, zox_tst_app_boot: initialize_pathing, initialize_sdl, spawn_engine_app (the window
  and its gpu context), what rendering's fixture did first (it now calls this, then glew and the renderer). The
  sdl tests set it with zox_tst_app_setup_or(NULL) (a full app boots its own); sdl_touch's setup also spawns a
  touchscreen on it (players' spawn_devices_on_app in a game); sdl_window_restore's setup boots it after clearing
  maximized. All 9 in apps' rendered build, 0.59-0.60s each (the process; the tests' own time is ms), suite 9/9
- sdl_alt_tab: its minimize and focus-back stages had no cap, a broken restore hung to the 120s timeout; each is
  capped at 120 frames, the checks then say what stuck. Its time check can't fail: enable_time and disable_time are
  stubs (timing/set, time never pauses), left as is
- sdl_window_mode, sdl_window_restore: offscreen the window keeps one size, fullscreen or not, so their restore size
  and maximized checks can't fail there (--visible can); the fullscreen flag checks can. sdl_vulkan_surface (vulkan
  only) is registered headless too and so runs in no suite either; it needs --visible and a renderer, left
- antitheses: quit events ignored: sdl_quit "timed out waiting for: the app to close after a quit event"; RESIZED
  not a resize: sdl_resize "a resized event didn't resize the app (WindowSize)"; SHOWN not an hdr change:
  sdl_hdr_events "window event [514] doesn't refresh HDR detection"; the pointer inside counting without focus:
  sdl_mouse_focus "with no focus at all (alt tabbed away), it's still in the window" (3 of 6); fake fingers' y
  flipped: sdl_touch "a finger down at [345x345], its zevice is at [345x115]"; the context not current: sdl_window
  "the window's opengl context isn't current", "no opengl context", "opengl doesn't answer"; focus gained not
  restoring: sdl_alt_tab "focus back (no restored event), it's still not rendering: stuck"; windowed not leaving
  fullscreen: sdl_window_mode and sdl_window_restore "windowed [1], still fullscreen". A WindowSize off by one at
  spawn passed sdl_window: the window's first resize event sets it before the check (its check is still real)

### ui

- before: 61 tests, 13 headless in ui's build, the 48 app ones in the full app (CI 111.5s together); not opted in, its
  rendered suite never run. Run in ui's own build, 22 of the app tests failed at first
- the ui fixture's bug: its player was a bare entity with DeviceMode only, so device_switch_system never ran on it
  and its mouse stayed Disabled (the prefab's): element_raycast_system skips a disabled device, so no fake pointer
  hit anything. 15 pointer tests (dropdown, menubar, scroll_*, window_resize, ui_mask, window_stack_input,
  input_focus_lifecycle, canvas_resize_input, shared_canvas_input, ...) failed or hung in ui's build. The fixture now
  enables its mouse and keyboard as a game's first input does, and gives its player DeviceModeDirty, LastDeviceMode
  and a touchscreen, so a touch switches it (header_touch waited on that)
- the fixture also spawns a keyboard and the canvas' tooltip (a game's player has both; the tooltip tests waited on
  it) and, by zox_tst_ui_screen_setup, a game camera under the ui camera drawn to the canvas' render texture
  (spawn_player_cameras, update_render_texture_post_processing on ShadersReady): eyelids, camera_viewport_spawn,
  window_docks (its camera link), ui3_cube_lines and ui3_layers use it
- zox_tst_ui_set_app (ui/tst/fixtures.c): marks an app test, and in a module build gives one with no setup of its
  own the ui fixture (zox_tst_set_setup_default); zox_tst_ui_setup_or / zox_tst_ui_screen_setup_or as the renderer's
- zox_tst_set_full (src/_/tst): an app test registered only in the full app (#ifndef zox_module_universe) kept by
  the full app's shards once its module is opted in; before, such a test counted as its module's app test and ran
  in no suite: rendering's gpu_restore was one (it ran nowhere since rendering was opted in), now full. tst.sh's
  module_has_app_tests sees zox_tst_ui_set_app too
- full app, with why: hdr_target, hdr_bloom, hdr_viewport_bloom (in ui's build brightness 1.5 and 3 read the same
  [556 556] and bloom adds nothing: its target clamps, made as the game's settings load: to look into); lit_mesh (the
  sun's light is set above ui: its faces read alike [42 36 36]); post_processing_toggle and _raw (the camera drawn
  straight to the screen, post processing off, is blank in ui's build); hdr_output, hdr_output_switch (vulkan)
- canvas_fade: bare entities, headless now (was an app test on the menus); text_order and ui_scale had no setup (the
  full app booted a game for them): on the menus. ui_scale's pop waits were frame caps (240, 120) on 0.22s and 0.16s
  time tweens: at a module build's frame rate the cap ran out first (it failed 1 run in 3, "wasn't deleted after
  popping out", "popped in to [1.002]"), now a 2s time cap after each pop. eyelids waits on its camera's render
  texture (its views were black before it was made)
- times: ui's build, 58 tests, 0.6-1.3s each but text_order 1.8s, window_resize_layout 2.4s, ui_scale 3s; the full
  app keeps 6 (and editor_realm, gpu_restore)
- antitheses: the fixture's mouse left disabled: 15 pointer tests fail (dropdown "outside click didn't close the
  popup", menubar "timed out waiting for: the mouse to hover the File menu", ...); trigger_canvas_fade_transition not
  stopping the old tween: canvas_fade "the old alpha tween stayed active during the transition handoff"; the pass'
  lids uniform 0: eyelids "part shut, the middle isn't under the lids [582 576]" and 5 "shut, ... is lit"; pop out
  not deleting: ui_scale "it wasn't deleted after popping out" and window_toggle "the first window to pop out and be
  deleted"

### editor

- before: 18 app tests in the full app (CI 45.8s); 7 (hierarchy_spawned, hierarchy_slots_hidden, inspector_shrink,
  files_move, hierarchy_prefabs, inspector_tooltip, title_icon) had no setup: the full app booted a game for each
- after: 17 in editor's own build on the ui fixture (zox_tst_ui_set_app, every one on the menus in the full app),
  24.7s for the 17 (0.6-1.2s each); editor_realm full app (Spawn Realm makes a game's realm, local_game)
- editor: waited 10 frames before every one of its 10 stages, and on the main menu (huds); now the fixture's canvas
  and each stage's own condition, the inspector rows' cap 30 frames. In editor's build its fixture player is a
  Player (the fps display shows on players' canvases) with a PlayerState (virtual_joystick_system reads it: without
  one it segfaulted, zox_getv on a missing component)
- in the full app the ui fixture's clear deleted the game screen's render texture, remade when the editor's docks
  dirtied the app: editor's canvas then ended with one more entity than it began. The clear keeps it now
- title_icon: a 20 frame floor after its header's parts exist, now its title held still (zox_tst_ui_settled)
- antitheses: titles never hidden (texts/sys/fit.c): title_icon "a narrow window's title still shows at font [4]";
  toggle_fps_viewer doing nothing: editor "timed out waiting for: the fps display and debug label's finished font
  textures"

### Shared fixtures (2026-12-11)

- `zox_tst_head_camera`, `zox_tst_head_camera_pitch` (bones/tst): the first person camera on a skeleton's head, pitched
  as mouse look does; replaced 11 copies (towns, sky, actions, vodes, huds, characters). vodes' block_break had borrowed
  skills' punch test helper for it
- `zox_tst_arm_skeleton_spawn` (bones/tst/arm_skeleton.c): a bare skeleton, chest and hips, head and camera, one arm
  as a generated body's; from punch_motion's own, now also place_glance, swing_motion, bite_hitch and punch_wind_up

### lights

- before: 18 headless (~0.6s each) and 9 app tests in the full app (CI: glow_view 7.86s, chunk_uvs 7.34s, water_light
  6.82s, block_sides 6.81s, gpu_light_stress 6.79s, gpu_mesh_neighbours 2.07s, gpu_light_views 1.05s); after: opted in,
  26 in its own suite (13 headless, 13 app on the renderer fixture), each ~0.6s but gpu_light_stress (its 6s run is the
  measurement); full app, local: block_sides 0.76s, chunk_uvs 0.77s, glow_view 0.87s, gpu_light_views 0.49s
- vacuous: gpu_compute_minimal, gpu_mesh_minimal, gpu_liquid_minimal returned at once with no compute context: headless
  in the module suite they passed [0] checks; gpu_lod_borders and gpu_lod_depths skipped their gpu halves. All five are
  app tests now, their ready waits on the compute context (gpu_mesh_lights_ready), the early returns gone
- glow_view checked nothing of the glow: the chunk3 fixture's glow stone had no BlockGlow and its one tile is white, so
  "blue past white" passed on white (221, glowing or not). The fixture's glow stone now has the game's BlockGlow 85; the
  view has a plain block beside it and checks the glow's face brighter, each channel (255 vs 229). Its fixed 10 frames
  are two camera passes. The bugs.md "glow_view fails" was stale: it passed, vacuously
- shared, lights/tst/chunk3_parent.c: zox_tst_views_setup (the renderer fixture, post processing off in a module
  build), zox_tst_views_app_ready (shaders; the menu's camera in the full app), zox_tst_views_only (no hud, the menu
  view hidden); glow_view, gpu_light_views, gpu_light_stress use them, models' views too
- antitheses: get_chunk_sides ignoring the neighbour chunk: block_sides fails "the block on the chunk's edge shows [122],
  not every face"; the compute mesher's liquid height ignored: gpu_liquid_minimal fails 8 of 18, "liquid mode [1] corner
  [0] is [0 1 0], expected [0 0.5 0]"; the cpu mesh's glow 0 (build_smooth): glow_view fails "the glow stone [229 229
  229] isn't drawn brighter than the plain block [229 229 229]" (the new check failed the same way before the fixture's
  BlockGlow); the gpu glows uniform 0 doesn't fail it (the fixture meshes on the cpu: the gpu glow is unchecked)
- still full app only: chunk_lod_toggle_side (a game test)

### models

- before: 10 headless (~0.6s each) and 6 app tests in the full app (CI: model_views 11.59s, instance_views 9.67s,
  gpu_mesh_views 6.80s, slime_view 6.75s, model_shapes 6.27s, vox_import 0.53s); after: opted in, 15 in its own suite
  (10 headless, 5 app on the renderer fixture): model_views, instance_views, slime_view, vox_import ~1.2s under load,
  gpu_mesh_views 7s (its 6s run is the measurement); full app, local: model_views 0.95s, instance_views 0.71s,
  slime_view 0.77s, vox_import 0.12s
- model_views and instance_views generated a realm (local_game, its body parts, items and food) to look at its first
  model: now a model of their own, a 16 voxel ball, a red core in a yellow band (spawn_vox_lods, its lods rebuilt); what
  they check (each viewport draws it, no clear wipes another) doesn't need the realm. Looking at a realm's model stays a
  tool: zox_tst_model (bsh/tools/model.sh) or zox_tst_seed set generates the realm in the full app as before
- slime_view waited on local_game before spawning its model, needed nothing of it
- model_shapes checks zoxel's realm content (gam/zoxel/sys body_parts.c, food.c: head, chest, cookie): moved to
  gam/zoxel/tst/models/model_shapes.c (a game test there, app), its helpers stay in models/tst/shapes.c (parts' body_views and
  outline_views use zox_tst_shapes_find). Its 30 frames after the needed models are for the rest: left
- antitheses: a viewport's clear not scissored (opengl zox_gpu_clear_rect clears the screen): model_views fails "view
  [+z] didn't draw the model, [0.00%] of its middle changed" (+z, +x, -z: each wiped by the next); a vox's .txt depth
  ignored (models ins/files.c, sys/load.c): vox_import fails "[top_hat] imported at depth [4], not 5", "[16x16x16], not
  [32x32x32]"
- found: the renderer fixture logs two "Invalid Link" errors at boot in models' build (slime_view passed with them before
  this change too), not chased

### terrains (2026-12-12)

- headless suite 35/35 before and after, each ~0.6s (stream_seams, stream_seams_atomic ~2.5s)
- glow_relight: was the test level and its player, a sealed room searched for in the generated ground near it (local,
  same load: 24.2s); now an all air chunk (air_chunk.c): a stone box built under the sky, the tunnel and glow stone dug
  in, the same 6 checks, 2.9s. It stays in gam/zoxel/tst/terrains (where master moved it for its player), its setup
  the menus not the level: it needs no player or game now, to move down to terrains with the gam tests' later pass.
  Its old room search near the player (zox_tst_room_find, zox_tst_room_chunk) is kept there, unused
- water_splash: its pool built was a fixed second, then no ChunkUpdate; now the pool's voxels all in the chunk and its
  queue empty (5.2-7.1s to 4.2s local); its splash out is waited on (after the rebase it came later than its 12
  frames, 3 runs under load); its 60 and 12 frame windows after each splash count extras (settle windows, kept)
- antitheses: emitters_light_chunk skipped (lights3/sys/emitters.c): glow_relight fails "loaded: [5] tunnel voxels
  darker than the glow stone lit them"; leaving the water never seen (collisions/eve/water_splash.c): water_splash
  fails "[0] splashes coming out of the water, not one". dark_relight_emitter off (lights3/sys/dark.c) passes both the
  old and the new glow_relight: the covered tunnel keeps blocks' light (the sun's dark floods the sky's channel only), so
  its "covered" check doesn't reach that function: a hole in its coverage, older than this
- glow_views, lamp_views pass at HEAD (bugs.md said they failed); glow_views' check (the stone brighter than the room's
  corner) would pass unglowing too: its glow is checked only by lamp_views' glass and lights' glow_view
- left at the first pass (why not done then): opting terrains in means all 47 app tests in its own build: glow_views
  and lamp_views look through the menu camera's post pass (bloom, tonemaps); terrain_render needs the level; the gpu meshing
  and smoke group is registered only outside the module build (#ifndef zox_module_universe) and would run nowhere once
  opted in; the rest (air chunk and chunk3 fixtures on the menus) need zox_tst_renderer_setup_or. Its own pass
- opted in (second pass): 59 in its own suite, 35 headless and 24 app on the renderer fixture. zox_tst_renderer_set_app
  (rendering/tst/fixture.c) marks an app test and, in a module build, gives one with no setup the renderer fixture; a
  setup of its own calls zox_tst_renderer_setup (a no-op in a full app). Check counts in the module build and the full
  app match for all 23 that pass in both; terrain_smoke, liquid(s)_smoke, perf_terrain read main_cameras[0] unchecked
  (aborted with no menu camera), now zox_tst_views_only (lights' chunk3_parent.c); their manual externs of nohud,
  noskybox, zox_disable_post_processing and zox_screenshot_request went (apps' and graphics' headers have them)
- tilemap: waited for any textured chunk mesh of a whole game (11.62s in CI), now the air chunk fixture with a bricks
  block, its own chunk's mesh (tst_tilemap_probe_system removed), 294 checks, 0.6s. In the full app the fixture realm
  gets the game's blocks too (51, 97 textures) and fails 84 checks: its dirt tiles don't match their textures (234 of
  256 pixels): the tilemap baked before the dirt textures changed, or a bug; not chased (it runs in terrains' build)
- two_streamers: the second streamer moved 0.0167 chunks a frame for 4s and the test ran 2s more; now 4 steps of a
  chunk, each waited on (its stream position caught up, not dirty, the queue empty, its land loaded), 2.4s local.
  coop_streamers: the middle one moved each second for 6s, then the queue empty for a second; now 6 steps each waited
  on the same way, settled on the queue empty 3 frames, 2.5s local
- antitheses: tilemap with tile indices off by one (blocks/sys/uvs.c) fails "block face [0] uvs point to tile [1], its
  texture is at [0]"; poly ground all one grey (poly/eve/mesh.c) fails poly_views "has no visible grass" on all 4
  views (in terrains' build); departures queued round only the streamer that moved (terrain_stream_system) stalls
  two_streamers on "both streamers' land to load"; a column's distance not its closest streamer's
  (terrain_stream_distance) fails coop_streamers "an outer streamer's own column took the middle one's distance [54]
  frames" and 2 more
- left: water_flow, oil_flow step by the wall clock (zox_water_flow_time 0.25s: water_flow 7s); a tick a frame may
  read neighbours whose edits aren't applied yet (untried). stream_unload's progress counts frames, so its stall
  detection never fires (240s timeout in its module build). glow_views in a module build: the ui fixture's screen
  camera (zox_tst_ui_screen_setup) drew 0 chunks, not chased
- dead code candidates: flatland_system (terrains/voxel/sys/flatlands.c) is registered nowhere, its flat ground is
  heights' zox_flatlands path; terrain_render duplicates terrain_smoke (a chunk mesh drawn) on the test level, kept
  (its uv count check is its own)

### bones

- 1 test before (ik_two_bone), 4 after: punch_motion, swing_motion and place_glance moved in from characters (they
  test bones' swing, IK and head look, nothing of characters'), on menus setup rather than characters' world setup
- times (module run, local): each ~2ms of test time; place_glance 0.60s in CI (the 2026-12-05 report's 15.17s was old)
- antithesis: the head's place nudge 0: place_glance fails "the head didn't turn to the place"; the glance kept past its
  swing: fails "the head didn't look ahead again [0.49]"; arm_ik_system not solving: punch_motion fails 4 of 6 (the
  elbow straight, the hand out of view, the palm not down); swing_motion fails 2 of 7 (the block not lifted above the
  guard, the hand not to the mouth)

### skills

- punch_wind_up: was a full game and its player (CI 45.0s), now the arm skeleton on a bare user with the melee skill,
  headless, 3.4s local with the same 11 checks; its fixed 1.5s guard wait is now the arm's guard weighed in
  (IKWeight); its 3s swing stays (the swing times by the wall clock, zox_current_time: a fixed dt can't shorten it
  without an engine change)
- antithesis: the hit at the press (melee_hit in melee_system, the old bug): fails "it hit [1] times before the swing's
  hit" and "[2] times at the swing's hit"; the twist not turning the head back: fails "the first person camera turned
  with the body [0.305]"
- determinism: still wall clock: swings time by zox_current_time (bones), so its windup samples vary with frame rate
  (it failed once under 16-way load, engine/tests.md). Follow-up: swings on the skeleton's clock (ClockTime),
  [realm_clock.md](realm_clock.md) Next 2 (head_look.c, swing_mark.c, ik/sys/swing.c), then a fixed dt makes it exact

### physics

- physics_long_frame: was on the test level with a player (app), now headless with no setup (it spawns two bare
  bodies): 8ms
- its long-step check was vacuous: the ready function runs before the frame's physics, so it measured the frame before
  the long one (1/60s): breaking the 0.1s cap failed only by chance through the paused body. It now takes each long
  frame's step and requires the cap reached (a long frame ran) and not passed
- antithesis: velocity ignoring the body's clock: fails "the clock-paused body moved [1.016667]"; the 0.1s cap removed:
  fails "the unpaused body's longest step was [0.016667]: no long frame ran" (uncapped, a 30s frame moves nothing),
  where before the fix it passed that check

### musics

- music_plays: needed zoxel's game (local_game's MenuMusicLink, spawned in gam/zoxel). The menu music spawn moved to
  musics (`spawn_menu_music_on`, on a holder); the test spawns it on its own holder, headless, 33ms, the same 3 checks.
  The game's boot wiring keeps a test of its own: `menu_music` (gam/zoxel/tst, app)
- all 6 musics tests headless, each under 4s
- antithesis: no notes played: fails "the menu music spawned no sounds"

### pickups

- pickup_pop: was a player on the test level (CI 32.1s), now a pickup from prefab_pickup popped by pop_pickup, headless,
  ~0.6s: the same 5 pop checks. Its sound listener checks (the game camera hears 3D sounds) weren't pickups': they
  moved to huds' split_screen (the first player's camera hears, the second's doesn't)
- deterministic: the pop's midpoint is run directly, its end is its end state, neither depends on frame times
- antithesis: the hop flattened: fails "the item didn't hop up"

### sounds

- Kimi's: 9 tests, 8 headless; sound_wav_decode app (SDL's wav loader); opted in (verified_modules)
- CI's sounds job failed (run 48596599525): its rendered build's packages; the job ran on ubuntu-latest (26.04), which
  lists no ubuntu packages. module_isolation and android_test now run on ubuntu-24.04 as the test containers

### characters (2026-12-12)

- the game tests stay in gam/zoxel/tst/characters (moved back slowly later); their twins below are new module tests,
  named apart: skeleton_reach, skeleton_arms_step, skeleton_guard_steady (src/bones/tst)
- arm_reach: a player (CI 21.6s); its twin on the arm skeleton, headless: the shoulder held (IKHeld) on a point, arm_ik
  and the hierarchy run directly until the hand is on it (1 run, 10 cap), the same 7 checks, ~2ms
- arms_in_step: a player walking on wall clock seconds (CI 40.3s); its twin on the arm skeleton with a left arm added, at a fixed
  1/60 dt: raised 0.7s, then until the arms swing mirrored 20 frames running (300 cap); +2 checks (the arm was raised
  out of the walk, the arms swung). ~0.1s headless, 92 frames
- guard_steady: a player on the test level (19.5s local); its twin on the arm skeleton on a bare owner the test turns and moves
  each frame, as physics does after the hierarchy. At headless frame times the old bug (the reach measured from the
  shoulder carried to now) showed 0.021 of reach, under its 0.05 limit: run at a fixed 10fps dt, where it shows 0.121
  (fixed: 0.0000)
- guard_pitch tried on the arm skeleton and left on the player in the void: there the lean off passes (the fixture's
  forearm is far in front of its camera, the body's is 0.02 from it): its checks hold for the generated body's
  proportions only
- footsteps: walks until 2 footsteps played (3s cap), 3.9s to 1.6s; swim: swims up until its top (rose, turned back
  down; 5s cap), climbs out until on the shore out of the water (4s cap), 10.9s to 4.6s (module run, local)
- still app: head_camera, skeleton_render (screenshots, draws), guard_pitch (above); game tests feet_planted,
  realm_pause unchanged
- antitheses (of the twins): IKTargetRotation ignored: arm_reach fails "the hand didn't turn to its target [-0.865]" (4 of 7); the
  right shoulder's walk phase +0.5: arms_in_step fails "the arms never swung in step 20 frames running [0]"; the swing's
  reach from the carried shoulder: guard_steady fails "the guard juddered in view turning [0.121 of reach]"; a stride
  4 times as long: footsteps fails "only [1] footsteps walking for up to [3s]"; no stroke up: swim fails "swimming up it
  reached [-2059.00] blocks over the surface" (it never rose)

### towns (2026-12-12)

- the town fixture (towns/tst/town_maps.c: zox_tst_town_regions, zox_tst_town_tunk; from home_ground's): the explicit
  world (world_only.c), the four regions round the origin, full detail tunks with flat maps at their towns step
- the game tests stay in gam/zoxel/tst/towns; their twins are new module tests named apart: town_fixture_maps,
  town_fixture_empty, town_fixture_homes (src/towns/tst), block_table_save (src/chunks/chunks3/tst/io.c)
- town_maps: a player's streamed world (CI 44.9s); its twin a town of its own (seed 4321, 64 wide, its homes and roads by
  their systems) over a 5x5 of tunks, until none is at its towns step (300 cap): the same 6 checks plus that cap, 25
  tunks, the town crossing them, 4225 columns, 1430 grass zones; 0.05s headless
- town_maps_empty: deleting a streamed tunk's region's towns (CI 43.9s); its twin the fixture's tunk in a region with none: it
  ends at once (60 frame cap); 0.03s
- town_homes: the player's region (CI 37.5s); its twin 4 bare regions of their own seeds at their towns step: the real
  region_towns_system, homes_spawn_system and town_roads_system till every town's roads are done (stopped before
  dungeons and population): 14 towns, 93 homes, 149 road segments (the player's region had 1-9 towns); 0.08s
- block_table (chunks' code: chunks3/io/sys/block_table.c): its twin block_table_save in chunks/chunks3/tst/io.c, a bare Realm with three
  bare blocks and a folder under the test dir, no player (CI 39.4s to 0.1s); now also an old table in another order
  with a saved chunk: its voxels remapped (old dirt 2, grass 1, a gone block air)
- still app: sea_level (a generated coast, its 4s stream settle before its capture), aesthetic_town and
  aesthetic_particles (captures, tools); game tests unchanged (home_glow still flaky)
- antitheses (of the twins): the wall band drawn as zone: town_maps fails "[710] columns in a town's wall band aren't wall"; a
  continue for a region with no towns: town_maps_empty fails "stuck at step [5]"; homes not kept inside the walls:
  town_homes fails "[13] home corners in or past their town's walls"; the remap skipped: block_table fails "[2183] of
  the saved chunk's voxels weren't remapped to the realm's blocks"

### items (2026-12-12)

- item_names and all_items (game tests, gam/zoxel/tst/items) boot the same game and give the same items: a merge
  candidate (one ~37s run fewer), left for when they move back
- item_sizes: its 1s of unchanged mesh counts is now its two meshes' vertices held 3 frames (300 cap); it and
  bite_hitch (the arm skeleton) run in items' own build, headless (item_sizes ~0.06s)
- tried headless and left app: ground_removed crashes in items' own build (core dump), furniture_fillers' breaks
  leave their fillers there ([26 0]); multi block removal needs something only the app has. furniture_place draws
  meshes; all_items needs the generated realm's items (oil, the last block)
- antitheses: the model's BlockScale halved in item_vox_bounds: item_sizes fails "mesh is [0.250] across, its model
  [0.125]: scaled to [2.00]"; a swing mark skipped: bite_hitch fails "chewed [2] of [3] bites after a hitch"

### huds (2026-12-12)

- before: 41 tests, 1 headless (load_bar_progress), the app ones in the full app (CI 416.9s). Not opted in; navigator_grid
  and split_screen sat under `#ifndef zox_module_universe` marked app: opted in, they'd have run in no suite
- the huds fixture (huds/tst/fixture.c): zox_tst_renderer_boot, a game linked to the app before its boot (Booted spawns
  its players on it, players' spawn_player takes the devices), spawn_devices_on_app, game_ui_players_ready_event (the
  first player's screen, as gam's) and the start menu on the game's boot state (gam's game_state observer,
  spawn_boot_menu). load_games' own setup boots it after making its saves (#ifdef zox_tst_huds_fixture). The ui
  fixture's canvas (terminal_*, taskbar_lifecycle, navigator_grid) reuses that player when a game's booted (ui fixture
  boot skipped on local_game, as the full app's boot canvas)
- module build fixes: options_tabs skips a tab with no settings (the game tab's are controllers'); terminal_args'
  debug setting is bone-gizmos (bones, below huds), was gravity-gizmos (debug's)
- mouse scripts: zox_tst_mouse_taken (ui/tst/helpers.c): the local mouse's pointer at the point, its button down or up
  with no edge this frame and the last (ZevicePointerOld), so raycast, click and what a click spawns have run; a
  negative check ("pressing didn't click") reads after it. zox_tst_mouse_step / _notch / _click_start (huds menus.c):
  a step till taken (60 frame cap), a wheel notch till the wheel's back to none, the start menu clicked once it's up
  (a click before it opened nothing: device_mode_ui_system opens the main menu on a device mode switch, the first click
  had switched it). Used by mouse_click, options_toggle, options_disabled, scroll_wheel, list_order, mouse_leave,
  tooltips, tooltip_blink, options_resize, options_tabs
- other waits: ui_leaks measures on the options settled (was 5 frames a step; ~6s alone); realm_name_input on its label
  drawn and it and the window held still (was 35 frames); tooltips' rests on the tooltip right or cleared (12 frames,
  now a 60 cap); tooltip_blink on its select and deselect tags through and a frame on (10); navigator_grid on the grid
  laid out, each move and the navigator released (frame 20, 30, 32, 58, 62, 90); load_games' 5 frame floor dropped;
  scroll_wheel's drag till the handle's at the top (12 frames); taskbar_lifecycle's close counts a window already gone
  (its timed pop out ended in one slow frame under load: failed 1 suite run)
- antitheses: every element ClickOnPress (ui/interaction/fun): mouse_click "pressing new game clicked it before
  release" (and 2 more), options_toggle "pressing the toggle toggled it before release"; ClickDisabled ignored:
  options_disabled "click [1]: the greyed HDR toggle turned on"; the wheel scrolling anywhere: scroll_wheel "wheel over
  empty space scrolled to [1]"; a list's first shown row off by one: list_order "scrolled down: [1] rows shown or
  hidden wrong" (its ChildIndex sort skipped passes, before and after: hovered rows don't move tables any more);
  tooltip_deselect_system's unlink of an unselected ui gone: tooltip_blink "the tooltip stuck after [10] of [10]
  blinks"; its text never cleared: tooltips "tooltip wasn't cleared after [40] of [40] sweeps"; the raycast keeping
  its target off the canvas: mouse_leave "off the canvas, new game is still the target"; text_fit never shrinking:
  realm_name_input "the name field [33 to 671] leaves its window"; an entity left on the canvas per options open:
  ui_leaks "canvas entities [423] after [9] cycles, baseline [414]"; saves unsorted: load_games "load menu's oldest
  save is [0]"; the stick's x unflipped: navigator_grid "the stick right went to [0], not [1]"; the crosshair tween
  from air: crosshair_scale "the terrain tween's midpoint is [1.500]"; close leaving its frame lit: taskbar_lifecycle
  "Fixture Alpha close did not dismiss its window and clear its frame"
- suite (huds' build, zox_tst_jobs=4, terrains' tests running alongside): 26/26 (taskbar_lifecycle failed once before
  its fix, passed 4/4 alone); the full app: the 20 changed or moved (split_screen, exit_game among them) pass, 1.5-3s
  each on the menus (ui_leaks 10s), split_screen 25s, exit_game 22s

### parts (2026-12-12)

- audited, unchanged: parts (24s local: every realm body part's model and icon, waited on as done, the generated
  realm's parts), parts_tabs (menus, 1.8s, conditions), parts_slot_layout, part_slot_definitions, equip_slot_type
  (pure); its 8 game tests (body_poses, body_views, body_weights, clothes, ik_poses, outline_views, punch_views,
  walk_views) are visual tools out of the suite

### Candidates (2026-12-11)

App tests that wait on a spawned player and take no screenshot (CI seconds, run 48596599525): the player is likely
incidental, a fixture (a bare body, the arm skeleton, an air chunk, a world of its own) may do. Each to be checked:

`coop_join_continue` 50.05, `npc_leash` 45.15, `town_maps` 44.90, `coop_respawn` 43.96, `town_maps_empty` 43.89, 
`music_crossfade` 42.70, `exit_game` 42.30, `perf_idle` 42.22, `network_join_game` 41.50, `ui3_occlusion` 40.88, 
`arms_in_step` 40.30, `bed_respawn` 40.16, `guard_steady` 40.14, `block_table` 39.40, `monster_sight` 39.27, 
`gamepad_reconnect_keyboard` 39.17, `doors` 38.78, `town_homes` 37.48, `npc_flee_hurt` 37.40, `slime_tentacle_wall` 
37.08, `all_items` 36.97, `window_toggle` 36.40, `quest_marker` 35.95, `auto_jump` 35.87, `crouch` 35.36, 
`npc_glance` 35.18, `npc_skill_switch` 34.87, `player_states` 34.27, `action_wheel` 34.09, `player_respawn` 32.10, 
`vegetation_chunks` 32.03, `find_quest` 31.58, `pipeline_syncs` 29.56, `shoot_burn` 29.50, `aura_poison` 29.48, 
`coop_saves` 29.37, `guard_pitch` 27.75, `glow_relight` 25.91, `quest_dialogue` 25.24, `bed_wake_pad` 24.71, 
`villager_guard` 23.79, `quest_tracking` 22.16, `arm_reach` 21.60, `player_spawn` 20.56, `door_rays` 19.06, 
`xr_continue` 18.59, `region_population` 18.51, `coop_continue` 18.17, `xr_stats` 17.69, `text_order` 16.98, 
`pause_menu` 16.40, `free_roam_pose` 14.30, `xr_billboards` 14.02, `xr_pointing` 12.94, `ui_leaks` 12.61, `editor` 
12.09, `ui_layout` 11.28, `xr_actionbar` 9.23, `xr_window_follow` 8.76, `ui_scale` 8.46, `xr_stick` 8.30, 
`options_disabled` 7.57, `mouse_click` 7.51, `tooltip_flick` 6.45, `tooltip_blink` 6.39, `scroll_wheel` 6.39, 
`skeleton_render` 6.27, `editor_realm` 5.67, `list_order` 4.77, `tooltips` 4.71, `inspector_shrink` 4.25, `exit_menu` 
3.22, `options_resize` 3.20, `files_move` 3.18, `options_toggle` 3.16, `mouse_leave` 2.68, `input_field` 2.12, 
`inspector_tooltip` 2.12, `network_host_game` 2.12, `realm_info` 2.11, `editor_menubar` 2.11, `window_docks` 2.10, 
`navigator_grid` 2.10, `network_menu_rooms` 1.61, `scroll_track` 1.61, `window_search` 1.60, `tooltip_gone` 1.60, 
`navigation_begin` 1.60, `slider_drag` 1.60, `sdl_text_input` 1.60, `menubar` 1.60, `menu` 1.60, 
`shared_canvas_input` 1.58, `tooltip_back_to_back` 1.58, `scroll_mask` 1.58, `load_games` 1.55, `camera_split_screen` 
1.07, `input_field_boundaries` 1.07, `dropdown` 1.06, `xr_huds` , `aesthetic_particles` , `home_door_glow` 

### names, settings (2026-12-11)
- no tests before; names: names_generate (pure: 1000 seeds stable, 2-4 syllables, capitalised, made of the
  syllables, 906 distinct, null buffer refused) and names_system (the system names a seeded entity, its flag cleared),
  each ms. settings: settings_args (/set and /toggle through set_setting_arg_event, synchronous in one check, its
  settings deleted before a frame so none is saved)
- antithesis: capitalising removed: fails "doesn't start with a capital" and "isn't made of the syllables"; every
  syllable from one seed: fails "only [66] distinct names" (the first version compared each name with the previous
  seed's only and passed it: strengthened); the system off by one seed: fails "named it [Tezi], its seed gives
  [Bitezi]"; float bounds ignored: fails "/set fog 2, out of [0 1], gave [Setting updated]"; /toggle always on:
  fails "the second /toggle gave [Setting on]"
- the listener checks moved into huds' split_screen: every split camera a listener fails "player [2]'s camera is also
  the sound listener"

### Second pass (2026-12-11, evening)

Fixed waits to conditions across 14 modules (agents in worktrees, each reviewed, all changed tests passed together in
one build: 74 tests). Modules stay "-" where app tests remain unaudited or the module isn't opted in yet. Done:
graphics (a first test), dialogues (a real bug found), particles (opted in).
- the largest wait left: controllers' zox_tst_spawn_settle (3s, ~100 tests): a condition there is the biggest
  single win, its own pass with a full suite run (done 2026-12-12: Player fixtures below)
- apps: its sdl tests need the renderer fixture's app before opting in
- npc_attacks (npcs) stalls at HEAD too ("the npc to hurt the player"), a game test
- the dialogue bug's pattern (a value set in an observer, read back in the same observer) may be elsewhere: zox_setv
  inside an observer is deferred, pass the value on

### Player fixtures: the settle and the level's setup (2026-12-12)

- `zox_tst_player_spawn_ready` (controllers/tst/_.c, ~100 tests through it, in every module above controllers and
  gam/zoxel/tst): its fixed 3s settle after the character spawned is now a condition, latched once reached: the player
  playing (its controls on, the game's ui spawned at play begin), the character standing (grounded, its block air,
  ground under it: `zox_tst_player_spawn_standing`) and its body drawn (`zox_drawn_skeleton_meshes` up since it
  spawned). It logs "settled after [0.6-1.4s]"; the old 3s is the cap ("not settled in [3.0s], going on": coop_continue,
  its second player). The spawn itself (realm generation ~6s, the level's stream ~5s locally) is the rest of a level
  test's time
- the test level is applied in the test's setup (games/tst/level.c), not at boot (core.Booted): a setup's own changes
  after `zox_tst_level_setup()` now win (at boot the level undid them, i.e. block voxes turned back off).
  xr_sim_setup unmarks `--tiny` before the level, as master's level fix (68e914d3a) meant
- found by the settle: gpu_restore_game shot its "before" picture while the play begin's vignette and blur were still
  easing in (2.5s, controllers3/sys/dialogue_player.c): "the settled picture's average colour changed [33.0]". It waits
  for them now (antithesis, the wait taken out: that failure); its other checks unchanged
- checked: the 96 tests through the spawn fixture or the level and every non-game test of the five modules (133 in all)
  on one build, 2 at a time beside other agents' runs: all pass

### controllers

- times (CI before, local after: 2 tests at a time, other agents running): every spawn test ~2.4s less (settle 3s to
  ~0.6s); on the level instead of the whole game (towns, npcs, vegetation): action_wheel 34.1s to 14.7s, player_states
  34.3s to ~22s, music_crossfade 42.7s to 23.1s (its new game on the level), gamepad_reconnect_keyboard and
  pipeline_syncs (the level turns no systems off: the same pipeline), coop_continue (where each spawns only)
- antitheses: gpu_restore_game's ease-in wait (above). The level changes keep each test's checks: action_wheel's notch,
  player_states' 15 states, the music's crossfade
- still app: they play the game through its player (spawn, input, menus); coop_join_continue keeps the whole game (its
  check is the second player's home in the first's closest town). Left: input hold frames, free_roam_pose's pose
  windows, the coop tests' second player not standing within the settle (they take the 3s cap)

### npcs

- region_population: was the whole game's first region (CI 18.5s), now headless: a bare terrain and region (512
  blocks from -256 x 0) with two towns through population_map_system, a second region not waiting on its population,
  0.08s, more checks (32x32 cells, the wild's corner the base, its state on to the end, the other region untouched).
  The game's run had towns only some seeds. Antithesis: towns ignored by the map fails "town [0]'s column is [40], not
  full" (both towns)
- npc_leash (CI 45.2s): ends once it's 1.5 nearer home walking +x (its check), not after 6 simulated seconds (~4s).
  Antithesis: the leash's turn home skipped (ai wander_system) fails "the npc didn't head home, [30.0] to [31.0] away"
- npc_flee_hurt (CI 37.4s): ends once fleeing and 2 further away, 3 simulated seconds the cap. Antithesis: flee
  health 0 fails "the hurt npc's behaviour is [3], not fleeing"
- the monster tests (monster_sight, slime_*, villager_guard, npc_skill_switch, shoot_burn, aura_poison) already wait
  on their state with caps; each ~2.4s less by the settle. Still app: npcs need the realm's generated characters
  (their prefabs, skills, models) and a body to fight. find_quest keeps the whole game (it finds a town)

### vodes, actions, xr

- vodes' and actions' own tests (src/<module>/**/tst) already run on fixtures (air chunk, menus, void): suites pass,
  unchanged. Their player tests are in gam/zoxel/tst, left as they are for now; each spawn there is ~2.4s faster by the
  settle
- xr: every xr sim test is on the level and through the settle; unchanged otherwise. Left: xr_menu's fixed frames
  before its two screenshots (25, 60: pictures to look at, nothing checks them)
- ready ideas for gam/zoxel/tst (tried, then dropped: the gam tests stay as they are for now):
  - doors and door_rays on the all air chunk in vodes (doors 38.8s in CI to 3.5s, door_rays 19.1s to 2.9s, the same
    checks; antitheses: DoorOpen not set fails "it stopped at stage [2]", a filler's offset ignored fails "[6] rays at
    the door found its neighbour"). It needs the test world (terrains/voxel/tst/world_only.c) to have the game's door
    filler (BlockFiller, light pass open, collider zox_block_open): without it a door's top stays solid open ("the
    door's top is solid to collisions"), as only the game's blocks have it
  - held_item, held_block on the void player, shot once the mesh is built and the arm raised, not 2s (17.9s to 9.0s;
    antithesis: the held mesh 0.05 off fails "[0.047] off the hand's centre"). bone_rebuild can't go to the void: its
    hat off never rebuilt the bones there ("the hat's bone was never gone")
  - actions' castbar, eat_swing, mirror_hat, place_hit need the realm's generated items, skills and equipment (and
    castbar, mirror the player's ui): a body with an actionbar and items fixture below controllers would take them

### Game tests back to their modules (2026-12-19)

gam/zoxel/tst's tests, one at a time, to the module whose feature they check, on a fixture of what they use (todo
32). Times are one run each on a shared, loaded machine (old: the full game; new: the test's own time).

| Game test | Now | Fixture | Before | After |
|---|---|---|---:|---:|
| pickups dropped_vox_item | pickups (app, full app) | world_only.c's realm, a red vox item of its own (as item_sizes'), its own camera | 4.9s | 1.0s |
| maps big_map | maps menu_map (app, full app); big_map a tool | ui fixture canvas, map_pixel's land (zox_tst_mp_land), spawn_map with MenuMap at zoom 10 | 156s | 1.3s |
| dungeons dungeon_view | kept: already a tool (a real dungeon to look at), its checks are dungeons_spawn | - | - | - |
| items all_items | items (headless) | a bare realm of 40 items, a character with a 16 slot inventory holding one | 99s | 0.01s |
| items item_names | items (headless), all_items' fixture | the same | 64s | 0.04s |
| quests quest_log_tracked | quests (app, full app) | ui fixture canvas and its player, a bare character, a quest tracker | 5.1s | 1.3s |
| quests quest_log_new | quests (app, full app) | the same | 11.7s | 1.9s |

- dropped_vox_item: the same checks (a cloned mesh, its vertices in the unit box, indices in range, drawn in the
  middle); the draw check counts red pixels (its model's colour) not any colour, so a sky can't pass it. Antithesis:
  spawn_item_mesh giving a vox item a cube fails "did not get its voxel mesh" and "[0] red pixels"
- menu_map: big_map's checks (a pan view, panned and zoomed more blocks a texel and drawn off the player, its arrow
  left of the middle, widened more texels at the same pixels a texel), waits on states not its 30 and 10 frame floors.
  At zoom 1 (12 blocks, ~35 pixels a texel) widening rounds the texel count by more than its 0.25 pixel tolerance:
  zoom 10 as a game's map (84 blocks, ~3 pixels). map_pixel's character got a Rotation3D (a map arrow reads it: a
  segfault without). Antithesis: the arrow never moved fails "the player's arrow is at [0], not left of the middle".
  big_map is a tool now (zox_tst_set_tool): its three pictures in a played game
- all_items, item_names: one fixture, two tests (the merge planned in items' records). The realm's last item stands
  for oil (it was the last). Antitheses: all_items_add_slots adding none fails "[15] of [40] realm items given" and
  "the realm's last item wasn't given"; a given item named its entity name fails item_names "[41] items aren't named"
- quest_log_tracked, quest_log_new: a canvas' quest log is its player's (quest_log_filter_system reads the canvas'
  PlayerLink), so the fixture gives the canvas' own player a bare character, not a second player. The capture
  quest_done.bmp (nothing checked it) is gone. Antitheses: a tracked icon's overlay never shown fails "doesn't show
  it's tracked" (3 checks); the log never dirtied by a new quest stalls quest_log_new
- next folders: actions, characters, huds, models, parts, sky, stats, terrains, towns, vodes, xr

### Found on the way (2026-12-11)
- block_crack_light (vodes) fails at 71a8c0015 too, before this pass: "it never got its crack vox drawn and seen
  (stage [2])"; for the vodes audit
- home_glow (towns) is flaky: 1 of 3 runs failed before the core polish, 2 of 3 after ("[n] of [7-10] glow stones
  don't light the room under them", the count varying); for the towns audit
- rendering, next: gpu_restore's assertion needs a populated app (every gpu resource a live app holds comes back), the
  main menu is its scene, but its 60-frame settle can wait on the gpu link counts holding still; vox_instance_render
  (18s in CI) waits for the game to show any vox instance, its check needs only one instance, its mesh and a camera:
  spawn those in rendering3 (an app fixture, no realm); gpu_restore_android is the device test (39s on android)
- gpu_restore's settle: 60 fixed frames became its gpu link and live counts holding still 5 frames (1.6s to 0.6s a
  run, 5/5); the android twin keeps its 60 (not run here). A hole found on the way, older than this pass:
  gpu_restore passes with textures' restore observer off (src/textures/_.c gpu_restore_textures_event), the textures
  remade but never refilled; links, live counts and the whole screen's average colour can't see blank ui textures.
  Its data belongs to textures (above rendering): texture restore needs its own test there, not a check in rendering's
- Vulkan (the flagship) for gpu and restore tests, planned: a test declares its backends (zox_tst_set_backends, opengl
  by default); tst.sh module_builds also prints rendered_vulkan when a module's app test declares vulkan, CI installs
  deps.sh --tests --vulkan and runs tst.sh all --module m --vulkan (lavapipe); full-app ones (gpu_restore) a vulkan
  shard of their own; readbacks and live counts become zox_gpu_* per backend (vulkan has zox_gpu_read_screen)
