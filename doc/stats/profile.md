# Profile
The current profile (bash bsh/tool.sh profile --save replaces it): git diff between commits shows what moved.
How to read it: doc/howto/profiling.md.

    bash bsh/tool.sh profile --save --bin bin/perf_vk/perf_vk.bin --tst perf_terrain --stress --far 8 --vertical 3 --gpu_meshing --novsync

2026-12-20, commit 419e9a148, vulkan device [AMD Radeon 780M Graphics (RADV PHOENIX)] api [1.4], load: 6.32, 3.75, 3.66

```
[run]: [1] frames, fps [5.0] (the game alone [5.0]) 1% low [5.0], median [200.63ms], over 33ms [1], over 100ms [1], slowest [201ms]
[run]: an average frame [200.63ms]: systems [189.51ms] (gpu waits in them [0.02ms]) flecs [200.04ms] (syncs [11.0] merges [8.24ms] observers [5.36ms] rematch [0.00ms] its own [2.29ms]) between frames [0.59ms] (the profiler [0.08ms] the test [0.30ms]); tables made [388.0] commands [1214] observer calls [32522]
[run]:       162ms 161.93ms a frame  shader_requests_system (held [161.93ms] cpu [161.93ms] runs [1.0] rows [1] a frame)
[run]:        11ms  11.19ms a frame  texture_stack_system (held [11.30ms] cpu [11.30ms] runs [3.0] rows [3] a frame)
[run]:         7ms   6.54ms a frame  vox_lod_gpu_mesh_system (held [6.54ms] cpu [6.54ms] runs [1.0] rows [79] a frame)
[run]:         4ms   4.00ms a frame  model_stack_system (held [4.00ms] cpu [4.00ms] runs [2.0] rows [8] a frame)
[run]:         4ms   3.87ms a frame  voxel_octree_optimize_system (held [3.91ms] cpu [27.18ms] runs [11.0] rows [11] a frame)
[run]:         1ms   1.01ms a frame  texture_rgba_upload_system (held [1.01ms] cpu [1.01ms] runs [1.0] rows [6] a frame)
[run]:         0ms   0.25ms a frame  biome_blocks_system (held [0.25ms] cpu [0.25ms] runs [1.0] rows [2] a frame)
[run]:         0ms   0.10ms a frame  initialize_mesh_texture_system (held [0.20ms] cpu [0.20ms] runs [6.0] rows [6] a frame)
[run]:         0ms   0.09ms a frame  app_gpu_end_system (held [0.09ms] cpu [0.09ms] runs [1.0] rows [0] a frame)
[run]:         0ms   0.05ms a frame  viewport_clear_system (held [0.05ms] cpu [0.05ms] runs [1.0] rows [0] a frame)
[run]:         0ms   0.05ms a frame  pre_initialize_system (held [0.08ms] cpu [0.51ms] runs [34.0] rows [134] a frame)
[run]:         0ms   0.03ms a frame  sdl_events_system (held [0.03ms] cpu [0.03ms] runs [1.0] rows [0] a frame)
[run]:         0ms   0.02ms a frame  key_down_reset_system (held [0.00ms] cpu [0.00ms] runs [0.0] rows [0] a frame)
[run]:         0ms   0.02ms a frame  camera_underwater_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[run]:         0ms   0.01ms a frame  device_switch_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[run]:         0ms   0.01ms a frame  vox_texture_system (held [3.67ms] cpu [0.08ms] runs [260.0] rows [260] a frame)
[run]:         0ms   0.01ms a frame  camera_render_ui_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[run]:         0ms   0.01ms a frame  transform2_children_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[run]:         0ms   0.01ms a frame  qol_shortcuts_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[run]:         0ms   0.01ms a frame  layout_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[run]:         0ms   0.18ms a frame  the other [117] systems that ran (of [651])
[run]: modules, ms a frame: shaders [161.93], textures [12.20], chunks3 [10.43], models [4.01], zoxgame [0.25], rendering [0.16], sdl [0.12], core [0.05], inputs [0.04], root [0.02], voxel_terrains [0.02], controllers3 [0.02],
[run]: 1% lows, [1] frames at [200.6ms]: shader_requests_system [161.93ms], texture_stack_system [11.19ms], vox_lod_gpu_mesh_system [6.54ms], model_stack_system [4.01ms],
[run]: frame [3] [200.63ms]: systems [189.51ms] (gpu waits in them [0.02ms]) flecs [200.04ms] (syncs [11.0] merges [8.24ms] observers [5.36ms] rematch [0.00ms] its own [2.29ms]) between frames [0.59ms] (the profiler [0.08ms] the test [0.30ms]); tables made [388.0] commands [1214] observer calls [32522]
[run]: frame [3]'s systems: shader_requests_system [161.93ms], texture_stack_system [11.19ms], vox_lod_gpu_mesh_system [6.54ms], model_stack_system [4.01ms], voxel_octree_optimize_system [3.87ms], texture_rgba_upload_system [1.01ms], biome_blocks_system [0.25ms], initialize_mesh_texture_system [0.10ms], app_gpu_end_system [0.09ms], viewport_clear_system [0.05ms],
[load]: [145] frames, fps [106.0] (the game alone [123.3]) 1% low [28.4], median [8.47ms], over 33ms [1], over 100ms [0], slowest [35ms]
[load]: an average frame [9.44ms]: systems [6.38ms] (gpu waits in them [0.40ms]) flecs [8.09ms] (syncs [10.0] merges [2.06ms] observers [1.28ms] rematch [0.00ms] its own [-0.34ms]) between frames [1.34ms] (the profiler [0.54ms] the test [0.79ms]); tables made [6.3] commands [484] observer calls [4674]
[load]:       116ms   0.80ms a frame  chunk_mesh_transition_system (held [0.80ms] cpu [0.80ms] runs [0.9] rows [1] a frame)
[load]:       111ms   0.76ms a frame  camera_render3_system (held [0.76ms] cpu [0.76ms] runs [1.0] rows [1] a frame)
[load]:       109ms   0.75ms a frame  chunk_gpu_mesh_system (held [0.98ms] cpu [0.98ms] runs [3.1] rows [108] a frame)
[load]:        65ms   0.45ms a frame  viewport_clear_system (held [0.45ms] cpu [0.45ms] runs [1.0] rows [0] a frame)
[load]:        49ms   0.34ms a frame  chunk_gpu_grid_system (held [0.57ms] cpu [5.82ms] runs [47.5] rows [142] a frame)
[load]:        46ms   0.32ms a frame  light_flood_system (held [0.60ms] cpu [4.45ms] runs [203.1] rows [1550] a frame)
[load]:        42ms   0.29ms a frame  model_stack_system (held [0.35ms] cpu [0.35ms] runs [0.9] rows [4] a frame)
[load]:        42ms   0.29ms a frame  chunk_gpu_fade_out_render_system (held [0.42ms] cpu [0.42ms] runs [2.2] rows [479] a frame)
[load]:        29ms   0.20ms a frame  vox_lod_gpu_mesh_system (held [0.22ms] cpu [0.22ms] runs [0.2] rows [6] a frame)
[load]:        28ms   0.19ms a frame  town_map_system (held [0.59ms] cpu [0.37ms] runs [15.8] rows [221] a frame)
[load]:        21ms   0.15ms a frame  stream_end_system (held [0.15ms] cpu [0.15ms] runs [0.9] rows [1] a frame)
[load]:        21ms   0.15ms a frame  chunk_gpu_render_system (held [0.17ms] cpu [1.09ms] runs [12.8] rows [596] a frame)
[load]:        18ms   0.13ms a frame  app_gpu_end_system (held [0.13ms] cpu [0.13ms] runs [1.0] rows [0] a frame)
[load]:        16ms   0.11ms a frame  voxel_octree_optimize_system (held [0.15ms] cpu [0.58ms] runs [7.2] rows [13] a frame)
[load]:        15ms   0.11ms a frame  light_beam_system (held [0.29ms] cpu [1.10ms] runs [203.1] rows [1550] a frame)
[load]:        13ms   0.09ms a frame  chunk_gpu_mesh_count_system (held [0.14ms] cpu [0.14ms] runs [16.5] rows [1725] a frame)
[load]:        12ms   0.08ms a frame  region_towns_system (held [0.08ms] cpu [0.08ms] runs [0.2] rows [4] a frame)
[load]:        11ms   0.08ms a frame  landfill_chunk_system (held [0.43ms] cpu [0.87ms] runs [14.7] rows [42] a frame)
[load]:        10ms   0.07ms a frame  texture_stack_system (held [0.07ms] cpu [0.07ms] runs [5.0] rows [13] a frame)
[load]:        10ms   0.07ms a frame  chunk_mesh_queue_add_system (held [0.09ms] cpu [0.09ms] runs [7.3] rows [626] a frame)
[load]:         9ms   0.06ms a frame  height_map_system (held [0.55ms] cpu [0.16ms] runs [15.8] rows [221] a frame)
[load]:         6ms   0.04ms a frame  biome_map_system (held [0.53ms] cpu [0.09ms] runs [15.8] rows [221] a frame)
[load]:         6ms   0.04ms a frame  dungeons_spawn_system (held [0.04ms] cpu [0.04ms] runs [0.1] rows [2] a frame)
[load]:         6ms   0.04ms a frame  chunk_border_heal_system (held [0.05ms] cpu [0.05ms] runs [1.4] rows [33] a frame)
[load]:         5ms   0.03ms a frame  block_vox_lights_system (held [0.62ms] cpu [0.39ms] runs [203.1] rows [1550] a frame)
[load]:         3ms   0.02ms a frame  camera_render_ui_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[load]:         3ms   0.02ms a frame  town_walls_system (held [0.45ms] cpu [0.33ms] runs [25.2] rows [66] a frame)
[load]:         3ms   0.02ms a frame  camera_underwater_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[load]:         3ms   0.02ms a frame  texture_rgba_upload_system (held [0.02ms] cpu [0.02ms] runs [0.2] rows [0] a frame)
[load]:         3ms   0.02ms a frame  sdl_events_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [0] a frame)
[load]:         3ms   0.02ms a frame  vodes_spawn_system (held [0.02ms] cpu [0.02ms] runs [8.2] rows [306] a frame)
[load]:         3ms   0.02ms a frame  light_node_reduce_system (held [0.45ms] cpu [0.16ms] runs [203.1] rows [1550] a frame)
[load]:         2ms   0.01ms a frame  terrain_stream_queue_system (held [0.01ms] cpu [0.01ms] runs [0.3] rows [0] a frame)
[load]:         2ms   0.01ms a frame  chunk_frustum_system (held [0.56ms] cpu [0.60ms] runs [203.1] rows [1550] a frame)
[load]:         2ms   0.01ms a frame  layout_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[load]:         2ms   0.01ms a frame  transform2_children_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[load]:         2ms   0.01ms a frame  town_roads_system (held [0.38ms] cpu [0.08ms] runs [44.7] rows [45] a frame)
[load]:         2ms   0.01ms a frame  chunk_gpu_transparent_render_system (held [0.01ms] cpu [0.01ms] runs [1.1] rows [9] a frame)
[load]:         2ms   0.01ms a frame  chunk_mesh_queue_system (held [0.00ms] cpu [0.00ms] runs [0.0] rows [0] a frame)
[load]:         2ms   0.01ms a frame  chunk_generated_system (held [0.45ms] cpu [0.12ms] runs [15.1] rows [55] a frame)
[load]:        50ms   0.34ms a frame  the other [264] systems that ran (of [651])
[load]: parts, ms (runs) a frame: gpu_grid_settle [0.981] (141.9), transition_collect [0.070] (143.8), transition_materials [0.420] (143.8), transition_plan_matches [0.165] (304.4), transition_prepare [0.066] (60.4), transition_commit [0.280] (27.6), gpu_grid_fetch [0.504] (66.2), gpu_grid_depths [0.266] (66.2), gpu_grid_fill [1.838] (66.2), gpu_grid_borders_pack [1.225] (66.2), gpu_mesh_order [0.017] (3.1), gpu_mesh_count_faces [0.304] (31.3), gpu_mesh_grow [0.013] (17.3),
[load]: modules, ms a frame: lights3 [3.02], render_cameras [0.79], rendering [0.46], chunks3 [0.37], towns [0.31], models [0.29], streaming [0.16], sdl [0.14], heights [0.14], textures [0.09], vodes3 [0.06], biomes [0.04],
[load]: 1% lows, [1] frames at [35.3ms]: dungeons_spawn_system [5.80ms], model_stack_system [4.18ms], vox_lod_gpu_mesh_system [2.04ms], height_map_system [0.85ms],
[load]: frame [9] [35.25ms]: systems [15.61ms] (gpu waits in them [0.01ms]) flecs [34.78ms] (syncs [10.0] merges [17.85ms] observers [22.80ms] rematch [0.00ms] its own [1.31ms]) between frames [0.47ms] (the profiler [0.46ms] the test [0.00ms]); tables made [241.0] commands [4013] observer calls [51431]
[load]: frame [9]'s systems: dungeons_spawn_system [5.80ms], model_stack_system [4.18ms], vox_lod_gpu_mesh_system [2.04ms], height_map_system [0.85ms], town_roads_system [0.71ms], biome_map_system [0.34ms], voxel_octree_optimize_system [0.20ms], camera_render3_system [0.16ms], homes_spawn_system [0.14ms], population_map_system [0.12ms],
[load]: frame [8] [26.74ms]: systems [22.80ms] (gpu waits in them [0.61ms], longest [frame fences] [0.60ms]) flecs [26.34ms] (syncs [10.0] merges [2.66ms] observers [1.55ms] rematch [0.00ms] its own [0.88ms]) between frames [0.40ms] (the profiler [0.39ms] the test [0.00ms]); tables made [94.0] commands [400] observer calls [10342]
[load]: frame [8]'s systems: region_towns_system [11.73ms], model_stack_system [3.59ms], vox_lod_gpu_mesh_system [3.07ms], voxel_octree_optimize_system [1.41ms], viewport_clear_system [0.64ms], texture_stack_system [0.46ms], height_map_system [0.34ms], biome_map_system [0.30ms], texture_rgba_upload_system [0.27ms], camera_render3_system [0.19ms],
[load]: frame [5] [24.46ms]: systems [19.04ms] (gpu waits in them [0.01ms]) flecs [24.06ms] (syncs [10.0] merges [3.75ms] observers [2.39ms] rematch [0.00ms] its own [1.28ms]) between frames [0.40ms] (the profiler [0.39ms] the test [0.00ms]); tables made [81.0] commands [357] observer calls [12622]
[load]: frame [5]'s systems: texture_stack_system [8.75ms], model_stack_system [3.97ms], vox_lod_gpu_mesh_system [2.25ms], camera_render3_system [1.04ms], texture_rgba_upload_system [0.73ms], voxel_octree_optimize_system [0.65ms], height_map_system [0.28ms], render_texture_initialize_system [0.17ms], biome_map_system [0.15ms], block_table_system [0.10ms],
[idle]: [387] frames, fps [386.9] (the game alone [523.5]) 1% low [266.0], median [2.53ms], over 33ms [0], over 100ms [0], slowest [4ms]
[idle]: an average frame [2.58ms]: systems [1.38ms] (gpu waits in them [0.02ms]) flecs [1.89ms] (syncs [10.0] merges [0.01ms] observers [0.00ms] rematch [0.00ms] its own [0.50ms]) between frames [0.70ms] (the profiler [0.67ms] the test [0.01ms]); tables made [0.0] commands [2] observer calls [6]
[idle]:       238ms   0.62ms a frame  camera_render3_system (held [0.62ms] cpu [0.62ms] runs [1.0] rows [1] a frame)
[idle]:        96ms   0.25ms a frame  chunk_gpu_fade_out_render_system (held [0.25ms] cpu [0.25ms] runs [0.4] rows [271] a frame)
[idle]:        49ms   0.13ms a frame  app_gpu_end_system (held [0.13ms] cpu [0.13ms] runs [1.0] rows [0] a frame)
[idle]:        49ms   0.13ms a frame  chunk_gpu_render_system (held [0.14ms] cpu [0.88ms] runs [16.0] rows [1245] a frame)
[idle]:        19ms   0.05ms a frame  viewport_clear_system (held [0.05ms] cpu [0.05ms] runs [1.0] rows [0] a frame)
[idle]:        12ms   0.03ms a frame  chunk_gpu_transparent_render_system (held [0.03ms] cpu [0.03ms] runs [2.0] rows [21] a frame)
[idle]:        10ms   0.03ms a frame  camera_underwater_system (held [0.03ms] cpu [0.03ms] runs [1.0] rows [1] a frame)
[idle]:         8ms   0.02ms a frame  camera_render_ui_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[idle]:         7ms   0.02ms a frame  sdl_events_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [0] a frame)
[idle]:         7ms   0.02ms a frame  chunk_frustum_system (held [0.13ms] cpu [0.56ms] runs [96.4] rows [1743] a frame)
[idle]:         6ms   0.02ms a frame  layout_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[idle]:         6ms   0.01ms a frame  transform2_children_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[idle]:         5ms   0.01ms a frame  terrain_characters_spawn_system (held [0.02ms] cpu [0.02ms] runs [6.0] rows [1743] a frame)
[idle]:         4ms   0.01ms a frame  device_switch_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[idle]:         3ms   0.01ms a frame  basic3_render_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[idle]:         3ms   0.01ms a frame  vodes_spawn_system (held [0.01ms] cpu [0.01ms] runs [3.0] rows [315] a frame)
[idle]:         3ms   0.01ms a frame  GenerateIncrementSystem (held [0.00ms] cpu [0.00ms] runs [0.0] rows [0] a frame)
[idle]:         2ms   0.01ms a frame  mesh_fade_system (held [0.05ms] cpu [0.09ms] runs [33.7] rows [1299] a frame)
[idle]:        91ms   0.24ms a frame  the other [286] systems that ran (of [651])
[idle]: parts, ms (runs) a frame:
[idle]: modules, ms a frame: render_cameras [0.64], lights3 [0.43], sdl [0.15], rendering [0.06], voxel_terrains [0.03], streaming [0.02], chunks3 [0.02], npcs [0.02], layouts [0.02], vodes3 [0.02], transforms2 [0.02], inputs [0.02],
[idle]: 1% lows, [3] frames at [3.8ms]: camera_render3_system [0.80ms], chunk_gpu_fade_out_render_system [0.32ms], chunk_gpu_render_system [0.17ms], app_gpu_end_system [0.15ms], viewport_clear_system [0.06ms],
[idle]: frame [491] [3.82ms]: systems [1.67ms] (gpu waits in them [0.03ms]) flecs [2.42ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [0.74ms]) between frames [1.40ms] (the profiler [1.35ms] the test [0.00ms]); tables made [0.0] commands [1] observer calls [0]
[idle]: frame [491]'s systems: camera_render3_system [0.56ms], chunk_gpu_render_system [0.21ms], app_gpu_end_system [0.18ms], viewport_clear_system [0.10ms], chunk_gpu_transparent_render_system [0.07ms], camera_underwater_system [0.05ms], sdl_events_system [0.03ms], camera_render_ui_system [0.03ms], layout_system [0.03ms], terrain_characters_spawn_system [0.03ms],
[idle]: frame [203] [3.74ms]: systems [2.29ms] (gpu waits in them [0.02ms]) flecs [3.02ms] (syncs [10.0] merges [0.02ms] observers [0.00ms] rematch [0.00ms] its own [0.71ms]) between frames [0.72ms] (the profiler [0.68ms] the test [0.00ms]); tables made [0.0] commands [1] observer calls [6]
[idle]: frame [203]'s systems: camera_render3_system [1.33ms], chunk_gpu_fade_out_render_system [0.95ms], chunk_gpu_render_system [0.13ms], app_gpu_end_system [0.11ms], viewport_clear_system [0.05ms], camera_render_ui_system [0.02ms], layout_system [0.02ms], chunk_frustum_system [0.02ms], sdl_events_system [0.02ms], transform2_children_system [0.02ms],
[idle]: frame [490] [3.72ms]: systems [1.77ms] (gpu waits in them [0.02ms]) flecs [2.83ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [1.06ms]) between frames [0.89ms] (the profiler [0.86ms] the test [0.00ms]); tables made [0.0] commands [1] observer calls [0]
[idle]: frame [490]'s systems: camera_render3_system [0.49ms], chunk_gpu_render_system [0.18ms], app_gpu_end_system [0.17ms], viewport_clear_system [0.06ms], camera_underwater_system [0.05ms], chunk_gpu_transparent_render_system [0.04ms], camera_render_ui_system [0.03ms], transform2_children_system [0.03ms], chunk_frustum_system [0.03ms], sdl_events_system [0.02ms],
[screenshot]: [1] frames, fps [40.4] (the game alone [43.6]) 1% low [40.4], median [24.76ms], over 33ms [0], over 100ms [0], slowest [25ms]
[screenshot]: an average frame [24.76ms]: systems [22.21ms] (gpu waits in them [2.20ms]) flecs [22.90ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [0.68ms]) between frames [1.86ms] (the profiler [0.90ms] the test [0.93ms]); tables made [0.0] commands [1] observer calls [0]
[screenshot]:        21ms  20.94ms a frame  app_gpu_end_system (held [20.94ms] cpu [20.94ms] runs [1.0] rows [0] a frame)
[screenshot]:         0ms   0.49ms a frame  camera_render3_system (held [0.49ms] cpu [0.49ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.18ms a frame  chunk_gpu_render_system (held [0.20ms] cpu [1.29ms] runs [16.0] rows [1245] a frame)
[screenshot]:         0ms   0.07ms a frame  viewport_clear_system (held [0.07ms] cpu [0.07ms] runs [1.0] rows [0] a frame)
[screenshot]:         0ms   0.04ms a frame  chunk_gpu_transparent_render_system (held [0.04ms] cpu [0.04ms] runs [2.0] rows [21] a frame)
[screenshot]:         0ms   0.03ms a frame  camera_render_ui_system (held [0.03ms] cpu [0.03ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.02ms a frame  transform2_children_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.02ms a frame  sdl_events_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [0] a frame)
[screenshot]:         0ms   0.02ms a frame  camera_underwater_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.02ms a frame  terrain_characters_spawn_system (held [0.03ms] cpu [0.03ms] runs [6.0] rows [1743] a frame)
[screenshot]:         0ms   0.02ms a frame  chunk_frustum_system (held [0.13ms] cpu [0.56ms] runs [96.0] rows [1743] a frame)
[screenshot]:         0ms   0.01ms a frame  layout_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.01ms a frame  device_switch_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.01ms a frame  basic3_render_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.01ms a frame  vodes_spawn_system (held [0.02ms] cpu [0.02ms] runs [3.0] rows [315] a frame)
[screenshot]:         0ms   0.01ms a frame  save_identify_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [0] a frame)
[screenshot]:         0ms   0.01ms a frame  GenerateIncrementSystem (held [0.00ms] cpu [0.00ms] runs [0.0] rows [0] a frame)
[screenshot]:         0ms   0.01ms a frame  light_flood_system (held [0.03ms] cpu [0.09ms] runs [96.0] rows [1743] a frame)
[screenshot]:         0ms   0.26ms a frame  the other [224] systems that ran (of [651])
[screenshot]: parts, ms (runs) a frame:
[screenshot]: modules, ms a frame: sdl [20.96], render_cameras [0.52], lights3 [0.25], rendering [0.08], voxel_terrains [0.03], transforms2 [0.03], npcs [0.02], streaming [0.02], chunks3 [0.02], inputs [0.02], layouts [0.02], vodes3 [0.02],
[screenshot]: 1% lows, [1] frames at [24.8ms]: app_gpu_end_system [20.94ms], camera_render3_system [0.49ms], chunk_gpu_render_system [0.18ms], viewport_clear_system [0.07ms],
[screenshot]: frame [536] [24.76ms]: systems [22.21ms] (gpu waits in them [2.20ms], longest [pixels readback] [2.18ms]) flecs [22.90ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [0.68ms]) between frames [1.86ms] (the profiler [0.90ms] the test [0.93ms]); tables made [0.0] commands [1] observer calls [0]
[screenshot]: frame [536]'s systems: app_gpu_end_system [20.94ms], camera_render3_system [0.49ms], chunk_gpu_render_system [0.18ms], viewport_clear_system [0.07ms], chunk_gpu_transparent_render_system [0.04ms], camera_render_ui_system [0.03ms], transform2_children_system [0.02ms], sdl_events_system [0.02ms], camera_underwater_system [0.02ms], terrain_characters_spawn_system [0.02ms],
[stream]: [189] frames, fps [147.9] (the game alone [204.7]) 1% low [49.6], median [6.85ms], over 33ms [0], over 100ms [0], slowest [20ms]
[stream]: an average frame [6.76ms]: systems [4.24ms] (gpu waits in them [0.02ms]) flecs [4.86ms] (syncs [10.0] merges [1.39ms] observers [0.71ms] rematch [0.00ms] its own [-0.76ms]) between frames [1.90ms] (the profiler [0.66ms] the test [1.21ms]); tables made [1.0] commands [242] observer calls [1865]
[stream]:       118ms   0.62ms a frame  camera_render3_system (held [0.62ms] cpu [0.62ms] runs [1.0] rows [1] a frame)
[stream]:        92ms   0.49ms a frame  chunk_mesh_transition_system (held [0.49ms] cpu [0.49ms] runs [0.9] rows [1] a frame)
[stream]:        77ms   0.41ms a frame  chunk_gpu_mesh_system (held [0.90ms] cpu [0.90ms] runs [8.4] rows [249] a frame)
[stream]:        45ms   0.24ms a frame  chunk_gpu_grid_system (held [0.64ms] cpu [5.73ms] runs [67.2] rows [120] a frame)
[stream]:        28ms   0.15ms a frame  chunk_gpu_fade_out_render_system (held [0.27ms] cpu [0.26ms] runs [3.5] rows [468] a frame)
[stream]:        28ms   0.15ms a frame  light_flood_system (held [0.33ms] cpu [1.56ms] runs [164.8] rows [1735] a frame)
[stream]:        26ms   0.14ms a frame  app_gpu_end_system (held [0.14ms] cpu [0.14ms] runs [1.0] rows [0] a frame)
[stream]:        18ms   0.09ms a frame  chunk_gpu_render_system (held [0.14ms] cpu [0.82ms] runs [47.8] rows [1206] a frame)
[stream]:        12ms   0.06ms a frame  town_map_system (held [0.45ms] cpu [0.12ms] runs [32.0] rows [248] a frame)
[stream]:        12ms   0.06ms a frame  viewport_clear_system (held [0.06ms] cpu [0.06ms] runs [1.0] rows [0] a frame)
[stream]:        11ms   0.06ms a frame  chunk_gpu_mesh_count_system (held [0.16ms] cpu [0.16ms] runs [34.2] rows [3085] a frame)
[stream]:         9ms   0.05ms a frame  landfill_chunk_system (held [0.30ms] cpu [0.56ms] runs [6.8] rows [10] a frame)
[stream]:         8ms   0.04ms a frame  light_beam_system (held [0.18ms] cpu [0.32ms] runs [164.8] rows [1735] a frame)
[stream]:         7ms   0.04ms a frame  chunk_border_heal_system (held [0.05ms] cpu [0.05ms] runs [1.4] rows [13] a frame)
[stream]:         5ms   0.03ms a frame  voxel_octree_optimize_system (held [0.06ms] cpu [0.18ms] runs [2.8] rows [4] a frame)
[stream]:         5ms   0.02ms a frame  chunk_mesh_queue_add_system (held [0.05ms] cpu [0.05ms] runs [6.6] rows [187] a frame)
[stream]:         5ms   0.02ms a frame  camera_render_ui_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[stream]:         4ms   0.02ms a frame  camera_underwater_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [1] a frame)
[stream]:         4ms   0.02ms a frame  sdl_events_system (held [0.02ms] cpu [0.02ms] runs [1.0] rows [0] a frame)
[stream]:         4ms   0.02ms a frame  height_map_system (held [0.44ms] cpu [0.07ms] runs [32.0] rows [248] a frame)
[stream]:         3ms   0.02ms a frame  chunk_frustum_system (held [0.45ms] cpu [0.67ms] runs [164.8] rows [1735] a frame)
[stream]:         3ms   0.02ms a frame  chunk_gpu_transparent_render_system (held [0.03ms] cpu [0.03ms] runs [4.2] rows [25] a frame)
[stream]:         3ms   0.01ms a frame  block_vox_lights_system (held [0.46ms] cpu [0.16ms] runs [164.8] rows [1735] a frame)
[stream]:         3ms   0.01ms a frame  layout_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[stream]:         3ms   0.01ms a frame  biome_map_system (held [0.41ms] cpu [0.03ms] runs [32.0] rows [248] a frame)
[stream]:         2ms   0.01ms a frame  transform2_children_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[stream]:         2ms   0.01ms a frame  device_switch_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[stream]:         2ms   0.01ms a frame  terrain_characters_spawn_system (held [0.02ms] cpu [0.02ms] runs [13.4] rows [1735] a frame)
[stream]:         2ms   0.01ms a frame  vodes_spawn_system (held [0.02ms] cpu [0.02ms] runs [5.3] rows [315] a frame)
[stream]:         2ms   0.01ms a frame  chunk_mesh_spawn2_system (held [0.01ms] cpu [0.01ms] runs [6.0] rows [179] a frame)
[stream]:         1ms   0.01ms a frame  GenerateIncrementSystem (held [0.00ms] cpu [0.00ms] runs [0.0] rows [0] a frame)
[stream]:         1ms   0.01ms a frame  town_walls_system (held [0.30ms] cpu [0.08ms] runs [8.8] rows [12] a frame)
[stream]:         1ms   0.01ms a frame  terrain_stream_queue_system (held [0.01ms] cpu [0.01ms] runs [0.3] rows [0] a frame)
[stream]:         1ms   0.01ms a frame  basic3_render_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[stream]:         1ms   0.01ms a frame  chunk_mesh_queue_system (held [0.00ms] cpu [0.00ms] runs [0.0] rows [0] a frame)
[stream]:         1ms   0.01ms a frame  chunk_mesh_spawn_system (held [0.01ms] cpu [0.01ms] runs [0.3] rows [4] a frame)
[stream]:         1ms   0.01ms a frame  light_node_reduce_system (held [0.32ms] cpu [0.07ms] runs [164.8] rows [1735] a frame)
[stream]:         1ms   0.01ms a frame  mesh_fade_system (held [0.38ms] cpu [0.17ms] runs [123.6] rows [1545] a frame)
[stream]:         1ms   0.01ms a frame  characters_can_spawn_system (held [0.45ms] cpu [0.11ms] runs [164.8] rows [1735] a frame)
[stream]:         1ms   0.01ms a frame  terrain_stream_system (held [0.01ms] cpu [0.01ms] runs [1.0] rows [1] a frame)
[stream]:        50ms   0.26ms a frame  the other [268] systems that ran (of [651])
[stream]: parts, ms (runs) a frame: gpu_grid_settle [0.832] (122.1), transition_collect [0.072] (59.2), transition_materials [0.245] (59.2), transition_plan_matches [0.092] (117.7), transition_prepare [0.042] (22.6), transition_commit [0.150] (14.1), gpu_grid_fetch [0.487] (70.7), gpu_grid_depths [0.286] (70.7), gpu_grid_fill [2.195] (70.7), gpu_grid_borders_pack [1.207] (70.7), gpu_mesh_order [0.057] (8.4), gpu_mesh_count_faces [0.203] (23.9), gpu_mesh_grow [0.003] (7.8), 
[stream]: modules, ms a frame: lights3 [1.74], render_cameras [0.65], sdl [0.16], rendering [0.08], towns [0.07], chunks3 [0.07], heights [0.07], voxel_terrains [0.04], vodes3 [0.03], npcs [0.02], streaming [0.02], inputs [0.02],
[stream]: 1% lows, [1] frames at [20.1ms]: light_flood_system [2.28ms], light_beam_system [1.39ms], town_map_system [0.73ms], camera_render3_system [0.54ms],
[stream]: frame [544] [20.14ms]: systems [10.09ms] (gpu waits in them [0.02ms]) flecs [19.20ms] (syncs [10.0] merges [8.44ms] observers [5.68ms] rematch [0.00ms] its own [0.67ms]) between frames [0.94ms] (the profiler [0.91ms] the test [0.00ms]); tables made [39.0] commands [814] observer calls [11398]
[stream]: frame [544]'s systems: light_flood_system [2.28ms], light_beam_system [1.39ms], town_map_system [0.73ms], camera_render3_system [0.54ms], voxel_octree_optimize_system [0.51ms], chunk_gpu_grid_system [0.46ms], chunk_gpu_mesh_system [0.34ms], chunk_mesh_transition_system [0.31ms], landfill_chunk_system [0.23ms], app_gpu_end_system [0.20ms],
[stream]: frame [545] [18.98ms]: systems [10.16ms] (gpu waits in them [0.03ms]) flecs [17.99ms] (syncs [10.0] merges [7.17ms] observers [4.49ms] rematch [0.00ms] its own [0.65ms]) between frames [0.99ms] (the profiler [0.97ms] the test [0.00ms]); tables made [7.0] commands [1102] observer calls [10127]
[stream]: frame [545]'s systems: light_flood_system [2.40ms], light_beam_system [1.22ms], town_map_system [0.99ms], chunk_mesh_transition_system [0.63ms], camera_render3_system [0.54ms], chunk_gpu_grid_system [0.38ms], chunk_gpu_mesh_system [0.36ms], app_gpu_end_system [0.23ms], light_node_reduce_system [0.19ms], chunk_gpu_render_system [0.12ms],
[stream]: frame [546] [17.35ms]: systems [9.63ms] (gpu waits in them [0.02ms]) flecs [14.38ms] (syncs [10.0] merges [6.03ms] observers [3.79ms] rematch [0.00ms] its own [-1.28ms]) between frames [2.97ms] (the profiler [1.04ms] the test [1.91ms]); tables made [7.0] commands [1156] observer calls [9257]
[stream]: frame [546]'s systems: light_flood_system [2.34ms], chunk_gpu_mesh_system [1.01ms], light_beam_system [0.68ms], camera_render3_system [0.64ms], town_map_system [0.59ms], chunk_mesh_transition_system [0.40ms], chunk_gpu_grid_system [0.38ms], app_gpu_end_system [0.19ms], terrain_stream_queue_system [0.12ms], chunk_border_heal_system [0.10ms],
```
