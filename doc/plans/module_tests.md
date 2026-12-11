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
| apps | 9 | 1 | 8 | 11.1 | - | fixed waits: sdl_window, sdl_resize, sdl_quit, sdl_touch, sdl_alt_tab wait on the window size, the resize or the touchscreen, not 10 frames (all pass in the full app). Not opted in: in its own build every sdl test waits for main_app forever (a module build boots no app): they need the renderer fixture's app first |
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
| chunks | 17 | 11 | 6 | 41.3 | done | opted in: gpu_mesh, gpu_mesh_grow, gpu_mesh_uvs, gpu_mesh_materials and gpu_vox_colors boot the renderer fixture in chunks' own build (a compute gl context, no game; 0.7s each, gpu_mesh 1.3s); icon_bake stays full-app for now (a realm's items' models, models is above: moves there with a one-model fixture); found on the way: test setups ran before --background was read (the fixture's window came up in the foreground, its compute 5s a test), now after every argument; suite 16/16 |
| neurals | 2 | 2 | 0 | 1.3 | done | neural_reward, neural_avoidance already minimal: pure brain maths once its prefabs exist, 1.3s for both |
| ui | 61 | 13 | 48 | 111.5 | - | fixed waits (2026-12-11 pass): tooltip_gone, tooltip_back_to_back, ui_scale, camera_viewport_spawn (stages 1-3), input_field, sdl_text_input, eyelids, lit_mesh (2 camera passes, as hdr's), hdr_output_screen wait on their state; window_resize_slow (now window_resize_frames) was missing from ui's app list (ran headless, the fixture never loaded). Antitheses: tooltip text kept fails "kept [15] characters", viewport PixelSize not resized fails "size [230x230], expected [401x301]". Suite 14/14; not yet in verified_modules (its rendered suite unrun) |
| weathers | 0 | 0 | 0 | 0.0 | done | sky_blend moved down from controllers (app, world setup, shaders, wall-clock 2.5s tween, 3.18s) to a bare skybox and fog camera, headless, 0.61s: exact quarter blend, clamp, tween wiring and restart, its end by moving the tween's start back (tween timing is animations'). Antitheses: no fog, no clamp, restart stacking a tween: each fails |
| lights | 27 | 18 | 9 | 36.0 | - | fixed waits: gpu_light_views shoots after two camera passes, not 5 frames. glow_view and glow_views fail their light pixel checks at HEAD (bugs.md), left; the gpu stress timings are measurements |
| models | 16 | 10 | 6 | 64.4 | - | fixed waits (2026-12-11 pass): model_views, instance_views, slime_view shoot after their clones are uploaded and two camera passes, not 10 frames each; colored_parent, colored_parent_shell, vox_see_through and model_shapes' frame floors dropped (their meshes built is the condition). Antithesis: the clones moved away fails "view [+z] didn't draw the model, [0.00%] of its middle changed" (at Scale1 0 it passed: a clone's mesh isn't scaled by Scale1). Left: model_shapes' 30 frames for the rest of the realm's models (it checks whichever have meshes: needs the realm's model list to wait on) |
| physics | 23 | 23 | 0 | 17.1 | done | physics_long_frame headless, cap check made real; antithesis recorded below; suite 23/23 |
| plots | 0 | 0 | 0 | 0.0 | done | new plot_lines (headless, bare samples, plot and lines, 2 frames, 0.6s): samples shift, limits (lowest, twice the highest), line heights. Found and fixed: plot_limit_system's else-if never raised the max for a sample that lowered the min (falling samples: max -199998); the profiler's frame samples started as malloc garbage (the editor's graph read it). Antitheses: push at the front, heights not from min: each fails |
| regions | 3 | 3 | 0 | 23.5 | done | 3 headless, already minimal (explicit seeds, a bare parent, no world): region_zones' 22s in the stats was its old full-app host (no setup autostarts a game), 0.63s in its own build; suite 3/3 |
| streaming | 4 | 4 | 0 | 2.6 | done | 4 headless; suite 4/4 |
| bones | 1 | 1 | 0 | 0.6 | done | 1 -> 4 tests (punch_motion, swing_motion, place_glance moved down from characters onto the arm skeleton fixture), each ~2ms; antithesis below; suite 4/4 |
| particles | 9 | 8 | 1 | 11.6 | done | opted in (verified_modules): particle_glow boots the renderer fixture in particles' own build (a camera of its own, no post processing, as render_smoke; the full app keeps the menu camera and bloom view), and waits on 24 living particles, not 40 frames; suite 9/9 isolated |
| tunks | 0 | 0 | 0 | 0.0 | done | new tunk_map_colors (headless, a hand built 2 chunk stack, no frames, 0.61s): top block per column shaded by height, empty black, not made while generating, made once. Antitheses: searching from the bottom, made while generating, chunk height ignored: each fails. Streaming systems (tunk_end, tunk2_death, which returns at once) are terrains' and run in its tests |
| vrays | 1 | 1 | 0 | 0.6 | done | raycast_stability already minimal: headless, pure raycasts, 0.6s |
| biomes | 2 | 2 | 0 | 12.3 | done | both pure (no ECS). biome_map 11.74s to 0.6s: its second climates were made per column (360000 times), now once, the same check (every column's biome from separately made climates). Antithesis: climates varying per call fails (columns differ). biome_heights already 0.58s |
| dialogues | 2 | 1 | 1 | 1.6 | done | dialogue_resize could not fail (antithesis: no rewrap on resize passed): the fixture window shows two lines, its line's long words cut the same at any width, and it was wrapped before the window laid out (5 columns). Now short words, wrapped to the laid out window first, checked equal to the line wrapped to its new box (120 frame cap). That found the bug it was for, in the full game: dialogue_ui_layout_event set the text's LayoutSize, deferred in an observer, then wrapped to the old one: fixed, dialogue_text_wrap takes the box (text_columns_in, text_rows_in). Antithesis: no rewrap fails "the line isn't wrapped to its [5] column box". Its 4 frame wait is the window laid out. voice_sounds pure; suite 2/2, full app passes |
| sky | 4 | 2 | 2 | 37.5 | done | new cloud_field (app: its clouds need the cloud shader's material; bare listener, terrain, realm, no level, 0.6s): count, height, around the listener, same seed same clouds, drift along the wind each frame (its deltas capped, so direction and a frame's most), wrapping. Antitheses: wind on x only, no wrap, unseeded: each fails. Still app: sky_clouds (35s, the screenshot over a real level looking up: the picture), sky_day (1.05s). day_night, cloud_cleanup headless |
| terrains | 82 | 35 | 47 | 300.0 | - | fixed waits (2026-12-11 pass): place_mesh, place_mesh_top, water_block, terrain_delete, poly_views wait on their meshes, deletions and camera passes. Antithesis: VoxelNodeDirty never added fails both place_mesh tests. water_splash kept its 1s (the pool condition was slower) |
| characters | 18 | 10 | 8 | 192.8 | - | fixed waits (2026-12-11 pass): footsteps, swim, doorway wait on their voxels placed (zox_tst_chunk_voxel), arm_reach on the hand reaching, head_camera on its camera still. Antithesis: IK target rotation ignored fails "the hand didn't turn to its target" |
| heights | 2 | 2 | 0 | 0.5 | done | landfill_refine, landfill_priority already minimal: one real realm, tunk and chunk, no world generation (zox_tst_world_setup only turns players off), 0.5s |
| combat | 0 | 0 | 0 | 0.0 | done | new combat_states, death_cleanup (headless, bare entities, timestamps set back not waited, 0.62s each): battle and back to peace frame by frame, the dead deleted after 2s with their camera kept. Antitheses: never leaving battle, camera not unparented, cleanup at once: each fails |
| markers | 0 | 0 | 0 | 0.0 | done | one spawn wrapper (spawn_marker, a label3): covered by npcs' quest_marker |
| vegetation | 4 | 3 | 1 | 35.1 | done | vegetation_chunks 32.03s (a generated world near the player, moving it to find a tree, the seed fixed) to 0.63s headless: one real realm, biome blocks, terrain, hand set tunk maps and 2 stacked chunks run through the real vegetation_chunk3_system: a crossing tree's wood and leaves, weeds, flowers, dirt and low ground, both chunks on to towns. Antitheses: upper chunk skipped, no soil, soil under trees: each fails. Its world generation is covered by terrains' own tests. trees, cover, across already pure |
| mountains | 1 | 1 | 0 | 0.5 | done | mountain_vegetation already minimal: headless, ready at once, 0.5s |
| projectiles | 0 | 0 | 0 | 0.0 | done | spawn_projectile only (its flight and hits are skills'): covered by skills' plague and npcs' npc_attacks |
| towns | 20 | 4 | 16 | 184.4 | - | fixed waits: town_maps waits on its tunks drawn, not 30 frames. Antithesis: wall band drawn as zone fails "[472] columns in a town's wall band aren't wall". home_glow still flaky |
| huds | 41 | 1 | 40 | 416.9 | - | fixed waits (2026-12-11 pass): 14 tests wait on their menus or elements settled (zox_tst_ui_settled, zox_tst_ui_text_drawn in ui/tst/helpers.c, zox_tst_menu_settled): exit_menu, font_glyphs, options_toggle, list_order, scroll_wheel, options_disabled, options_tabs, ui_layout, tooltips, tooltip_blink, mouse_leave, game_log, realm_info, coop_pause. Antitheses: game_log lines not moving up fails "[8] lines up, not 1 to 6", coop_pause no fade back fails "player [1]'s screen is still dark [0.72]". Left: input hold frames, coop_billboards' 20 frames, exit_game's 30 (closing while streaming is its point) |
| editor | 18 | 0 | 18 | 45.8 | - |  |
| maps | 1 | 1 | 0 | 0.6 | done | map_pixel already minimal: headless, hand filled tunk colours, condition waits only, 0.6s; new map_markers (headless, bare map, view and 4 markers, 0.63s): east, north as flipped, off the map on its edge (level and diagonal), facing. Antitheses: flip ignored, no edge, block scale ignored: each fails |
| stats | 6 | 1 | 5 | 169.4 | done | window_toggle (36.4s, a level, 1s waits) moved to ui on its fixture (0.7s, waits on scale and deletion). statbars_hide: its bars' idle moved back once, not waited (5s); 16s, the rest the level (antithesis: never hiding fails, its first check). Still app, game flow over a real player: id_window (its mug shot rendered), player_respawn, coop_respawn (death fast-forwarded already, the time is the level), stat_icon_overlays. sleep_regen headless |
| items | 8 | 2 | 6 | 71.1 | - | fixed waits: ground_removed, block_data_queue, furniture_fillers wait on the voxels and block data they check (120 frame caps), each passes. Antithesis: grass and flowers not needing ground fails "grass is [8] after its ground went". App tests left: item_sizes (1s steady), the rest unaudited |
| skills | 2 | 2 | 0 | 46.1 | done | punch_wind_up headless on the arm skeleton (45s -> 3.4s); antithesis recorded below; suite 2/2. Open: swings on wall clock |
| crafting | 0 | 0 | 0 | 0.0 | done | a prefab and spawn_player_menu_crafting, which nothing calls (dead, to remove or wire up) |
| parts | 13 | 3 | 10 | 156.2 | - |  |
| vodes | 29 | 3 | 26 | 211.2 | - | fixed waits (2026-12-11 pass): gravity_cube, gravity_flip, door_rays, door_save, bed_sleep wait on their state. Antitheses: cube direction ignored fails "[198] voxels' fields aren't the cubes' spheres", eyes not opened fails "awake its eyes aren't open". Left: block_break (wall clock phases), block_activate (its 5 frames also watch for no window) |
| actions | 11 | 3 | 8 | 166.0 | - |  |
| dungeons | 0 | 0 | 0 | 0.0 | done | new dungeons_spawn (headless, bare regions, 2 frames, 0.62s; full build too): count within its seed's, no overlaps, same layout shifted with the region, avoids a placed town, finished regions untouched. Antitheses: ignoring placed zones, seeding by place, no state gate: each fails. dungeon_block_system (walls, needs chunks and zox_rand) untested: nothing spawns DungeonWallType entities |
| ai | 0 | 0 | 0 | 0.0 | done | new npc_behaviours (headless, 6 bare npcs and an attacker, 3 frames, 0.61s; full build twice): battle to attack or flee (hurt, coward), peace back to default (follow kept), speeds, first swing after observing, idle still, flee 4 away level from its attacker. Antitheses: hurt ignored, fleeing towards, peace keeps attacking: each fails. Sight, aggro, attack and movement need bodies and are npcs' (monster_sight, npc_attacks) |
| pickups | 2 | 2 | 0 | 32.6 | done | pickup_pop headless (32s -> ms), listener checks moved to huds split_screen; antithesis below; suite 2/2 |
| quests | 3 | 1 | 2 | 33.3 | done | quest_tracking 22.16s (a level, a player, frame waits) to 0.62s headless: bare realm quests, character, player, canvas tracker, same checks. Antitheses: old quest keeps the tracker, untrack keeps the text, tracker not linked: each fails. Still app: quest_log_tracked (10.6s, opens the real quest log menu and finds its icon: a menus integration test) |
| controllers | 44 | 4 | 40 | 549.0 | - | fixed waits (2026-12-11 pass): void_player (the shared void fixture: its skeleton drawn, not 30 frames), tooltip_flick, player_states, physics_turn, action_wheel, coop_gamepad_reconnect, resume_no_punch, item_split wait on their state. Antitheses: tooltip text event skipped fails "isn't showing the last icon's text", half turn fails "settled at [0.320] of [0.640]". Left: zox_tst_spawn_settle's 3s (~100 tests: the biggest win, its own pass), input hold timings, free_roam_pose's pose windows |
| npcs | 44 | 6 | 38 | 605.9 | - | fixed waits (2026-12-11 pass): npc_quests, chest_weights, npc_despawn, npc_glance, find_quest, quest_dialogue, npc_talk, dialogue_aim, furniture_rotation, block_vox_hits wait on their state. Antitheses: despawn margin out by one fails "did not despawn", no quest reward fails "[1] cookies after". npc_attacks stalls ("the npc to hurt the player") at HEAD too (game test); dialogue_aim still fails under 10-way load (bugs.md) |
| debug | 5 | 0 | 5 | 41.8 | done | coop_map_markers 38.68s to 19s (alone): where markers go moved to maps' map_markers, it keeps that each coop minimap marks the other (map_initialize_system, a real coop game: app). Antithesis: no markers spawned stalls on them. visual_tests, gizmo_settings use the ui fixture (1.6s); split_screen_huds, coop_map_markers_flight are game tools |
| xr | 23 | 2 | 21 | 159.4 | - |  |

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

### Shared fixtures (2026-12-11)

- `zox_tst_head_camera`, `zox_tst_head_camera_pitch` (bones/tst): the first person camera on a skeleton's head, pitched
  as mouse look does; replaced 11 copies (towns, sky, actions, vodes, huds, characters). vodes' block_break had borrowed
  skills' punch test helper for it
- `zox_tst_arm_skeleton_spawn` (bones/tst/arm_skeleton.c): a bare skeleton, chest and hips, head and camera, one arm
  as a generated body's; from punch_motion's own, now also place_glance, swing_motion, bite_hitch and punch_wind_up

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
  single win, its own pass with a full suite run
- apps: its sdl tests need the renderer fixture's app before opting in
- npc_attacks (npcs) stalls at HEAD too ("the npc to hurt the player"), a game test
- the dialogue bug's pattern (a value set in an observer, read back in the same observer) may be elsewhere: zox_setv
  inside an observer is deferred, pass the value on

### Found on the way (2026-12-11)
- block_crack_light (vodes) fails at 71a8c0015 too, before this pass: "it never got its crack vox drawn and seen
  (stage [2])"; for the vodes audit
- home_glow (towns) is flaky: 1 of 3 runs failed before the core polish, 2 of 3 after ("[n] of [7-10] glow stones
  don't light the room under them", the count varying); for the towns audit
- bsh/tools/test_component_headers.sh fails at its first compile at HEAD as before: the generated maths/_.h calls
  randf_range before declaring it, then returns int for int2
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
