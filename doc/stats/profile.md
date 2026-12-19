# Profile
The current profile (bash bsh/tool.sh profile --save replaces it): git diff between commits shows what moved.
How to read it: doc/howto/profiling.md.

    bash bsh/tool.sh profile --save --bin bin/perf_vk/perf_vk.bin --tst perf_terrain --stress --far 8 --vertical 3 --gpu_meshing --novsync

2026-12-20, commit c4c192e82 and changes (the transition face walk), vulkan device [AMD Radeon 780M Graphics (RADV PHOENIX)] api [1.4], load: 0.58, 1.72, 2.62

```
[run]: [1] frames, fps [5.2] (the game alone [5.2]) 1% low [5.2], median [193.85ms], over 33ms [1], over 100ms [1], slowest [194ms]
[run]: an average frame [193.85ms]: systems [182.92ms] (gpu waits in them [0.01ms]) flecs [193.30ms] (syncs [11.0] merges [8.19ms] observers [5.36ms] rematch [0.00ms] its own [2.20ms]) between frames [0.55ms] (the profiler [0.08ms] the test [0.28ms]); tables made [388.0] commands [1214] observer calls [32522]
[run]:       156ms 156.11ms a frame  shader_requests_system (cpu [156.11ms] runs [1.0] rows [1] a frame)
[run]:        11ms  11.21ms a frame  texture_stack_system (cpu [11.34ms] runs [3.0] rows [3] a frame)
[run]:         6ms   6.23ms a frame  vox_lod_gpu_mesh_system (cpu [6.23ms] runs [1.0] rows [79] a frame)
[run]:         4ms   4.01ms a frame  model_stack_system (cpu [4.01ms] runs [2.0] rows [8] a frame)
[run]:         3ms   3.20ms a frame  voxel_octree_optimize_system (cpu [21.69ms] runs [11.0] rows [11] a frame)
[run]:         1ms   0.89ms a frame  texture_rgba_upload_system (cpu [0.89ms] runs [1.0] rows [6] a frame)
[run]:         0ms   0.25ms a frame  biome_blocks_system (cpu [0.25ms] runs [1.0] rows [2] a frame)
[run]:         0ms   0.09ms a frame  initialize_mesh_texture_system (cpu [0.18ms] runs [6.0] rows [6] a frame)
[run]:         0ms   0.09ms a frame  pre_initialize_system (cpu [0.59ms] runs [34.0] rows [134] a frame)
[run]:         0ms   0.09ms a frame  app_gpu_end_system (cpu [0.09ms] runs [1.0] rows [0] a frame)
[run]:         0ms   0.04ms a frame  viewport_clear_system (cpu [0.04ms] runs [1.0] rows [0] a frame)
[run]:         0ms   0.03ms a frame  key_down_reset_system (cpu [0.00ms] runs [0.0] rows [0] a frame)
[run]:         0ms   0.24ms a frame  the other [119] systems that ran (of [651])
[run]: modules, ms a frame: shaders [156.11], textures [12.09], chunks3 [9.45], models [4.01], zoxgame [0.26], rendering [0.14], sdl [0.11], core [0.09], inputs [0.04], root [0.02], voxel_terrains [0.02], render_cameras [0.01],
[run]: 1% lows, [1] frames at [193.8ms]: shader_requests_system [156.11ms], texture_stack_system [11.20ms], vox_lod_gpu_mesh_system [6.23ms], model_stack_system [4.01ms],
[run]: frame [3] [193.85ms]: systems [182.92ms] (gpu waits in them [0.01ms]) flecs [193.30ms] (syncs [11.0] merges [8.19ms] observers [5.36ms] rematch [0.00ms] its own [2.20ms]) between frames [0.55ms] (the profiler [0.08ms] the test [0.28ms]); tables made [388.0] commands [1214] observer calls [32522]
[run]: frame [3]'s systems: shader_requests_system [156.11ms], texture_stack_system [11.20ms], vox_lod_gpu_mesh_system [6.23ms], model_stack_system [4.01ms], voxel_octree_optimize_system [3.20ms], texture_rgba_upload_system [0.88ms], biome_blocks_system [0.25ms], initialize_mesh_texture_system [0.09ms], pre_initialize_system [0.09ms], app_gpu_end_system [0.09ms],
[load]: [158] frames, fps [111.8] (the game alone [130.5]) 1% low [29.4], median [8.05ms], over 33ms [1], over 100ms [0], slowest [34ms]
[load]: an average frame [8.95ms]: systems [6.13ms] (gpu waits in them [0.38ms]) flecs [7.64ms] (syncs [10.0] merges [1.85ms] observers [1.14ms] rematch [0.00ms] its own [-0.34ms]) between frames [1.30ms] (the profiler [0.53ms] the test [0.76ms]); tables made [5.9] commands [443] observer calls [4293]
[load]:       127ms   0.80ms a frame  chunk_gpu_mesh_system (cpu [1.00ms] runs [3.3] rows [123] a frame)
[load]:       115ms   0.73ms a frame  chunk_mesh_transition_system (cpu [0.73ms] runs [0.9] rows [1] a frame)
[load]:        75ms   0.47ms a frame  camera_render3_system (cpu [0.84ms] runs [2.0] rows [2] a frame)
[load]:        69ms   0.44ms a frame  viewport_clear_system (cpu [0.44ms] runs [1.0] rows [0] a frame)
[load]:        50ms   0.32ms a frame  light_flood_system (cpu [4.05ms] runs [196.2] rows [1566] a frame)
[load]:        48ms   0.30ms a frame  chunk_gpu_grid_system (cpu [5.54ms] runs [44.0] rows [126] a frame)
[load]:        42ms   0.26ms a frame  model_stack_system (cpu [0.32ms] runs [0.8] rows [3] a frame)
[load]:        29ms   0.18ms a frame  vox_lod_gpu_mesh_system (cpu [0.20ms] runs [0.2] rows [5] a frame)
[load]:        28ms   0.18ms a frame  town_map_system (cpu [0.34ms] runs [15.8] rows [224] a frame)
[load]:        23ms   0.15ms a frame  stream_end_system (cpu [0.15ms] runs [1.0] rows [1] a frame)
[load]:        23ms   0.15ms a frame  chunk_gpu_fade_out_render_system (cpu [0.39ms] runs [4.4] rows [960] a frame)
[load]:        21ms   0.13ms a frame  app_gpu_end_system (cpu [0.13ms] runs [1.0] rows [0] a frame)
[load]:       213ms   1.35ms a frame  the other [292] systems that ran (of [651])
[load]: parts, ms (runs) a frame: transition_collect [0.066] (142.6), transition_materials [0.382] (142.6), transition_plan_matches [0.148] (285.6), transition_prepare [0.058] (54.9), transition_commit [0.248] (25.0),
[load]: modules, ms a frame: lights3 [2.73], render_cameras [0.49], rendering [0.46], chunks3 [0.34], towns [0.28], models [0.26], streaming [0.16], sdl [0.15], heights [0.11], textures [0.08], vodes3 [0.07], dungeons [0.04],
[load]: 1% lows, [1] frames at [34.0ms]: dungeons_spawn_system [5.60ms], model_stack_system [4.04ms], vox_lod_gpu_mesh_system [2.46ms], height_map_system [0.84ms],
[load]: frame [9] [34.00ms]: systems [15.41ms] (gpu waits in them [0.01ms]) flecs [33.51ms] (syncs [10.0] merges [17.27ms] observers [22.32ms] rematch [0.00ms] its own [0.83ms]) between frames [0.50ms] (the profiler [0.48ms] the test [0.00ms]); tables made [241.0] commands [4015] observer calls [51433]
[load]: frame [9]'s systems: dungeons_spawn_system [5.60ms], model_stack_system [4.04ms], vox_lod_gpu_mesh_system [2.46ms], height_map_system [0.84ms], town_roads_system [0.76ms], biome_map_system [0.37ms], voxel_octree_optimize_system [0.20ms], population_map_system [0.15ms], camera_render3_system [0.14ms], homes_spawn_system [0.13ms],
[load]: frame [8] [25.47ms]: systems [21.73ms] (gpu waits in them [0.17ms], longest [frame fences] [0.17ms]) flecs [25.07ms] (syncs [10.0] merges [2.55ms] observers [1.51ms] rematch [0.00ms] its own [0.79ms]) between frames [0.40ms] (the profiler [0.39ms] the test [0.00ms]); tables made [94.0] commands [399] observer calls [10341]
[load]: frame [8]'s systems: region_towns_system [11.35ms], model_stack_system [3.49ms], vox_lod_gpu_mesh_system [2.93ms], voxel_octree_optimize_system [1.32ms], texture_stack_system [0.45ms], height_map_system [0.30ms], biome_map_system [0.29ms], texture_rgba_upload_system [0.28ms], viewport_clear_system [0.21ms], camera_render3_system [0.16ms],
[load]: frame [5] [24.30ms]: systems [18.93ms] (gpu waits in them [0.01ms]) flecs [23.93ms] (syncs [10.0] merges [3.64ms] observers [2.31ms] rematch [0.00ms] its own [1.36ms]) between frames [0.38ms] (the profiler [0.36ms] the test [0.00ms]); tables made [81.0] commands [359] observer calls [12625]
[load]: frame [5]'s systems: texture_stack_system [9.05ms], model_stack_system [3.99ms], vox_lod_gpu_mesh_system [2.03ms], camera_render3_system [0.98ms], texture_rgba_upload_system [0.70ms], voxel_octree_optimize_system [0.54ms], height_map_system [0.29ms], render_texture_initialize_system [0.17ms], biome_map_system [0.14ms], block_table_system [0.11ms],
[idle]: [368] frames, fps [367.6] (the game alone [481.5]) 1% low [272.1], median [2.62ms], over 33ms [0], over 100ms [0], slowest [4ms]
[idle]: an average frame [2.72ms]: systems [1.57ms] (gpu waits in them [0.03ms]) flecs [2.06ms] (syncs [10.0] merges [0.01ms] observers [0.00ms] rematch [0.00ms] its own [0.48ms]) between frames [0.66ms] (the profiler [0.64ms] the test [0.00ms]); tables made [0.0] commands [2] observer calls [6]
[idle]:       150ms   0.41ms a frame  camera_render3_system (cpu [0.74ms] runs [2.0] rows [2] a frame)
[idle]:        56ms   0.15ms a frame  app_gpu_end_system (cpu [0.15ms] runs [1.0] rows [0] a frame)
[idle]:        43ms   0.12ms a frame  chunk_gpu_fade_out_render_system (cpu [0.22ms] runs [0.8] rows [532] a frame)
[idle]:        27ms   0.07ms a frame  viewport_clear_system (cpu [0.07ms] runs [1.0] rows [0] a frame)
[idle]:        26ms   0.07ms a frame  chunk_gpu_render_system (cpu [0.83ms] runs [32.0] rows [2490] a frame)
[idle]:         9ms   0.03ms a frame  chunk_gpu_transparent_render_system (cpu [0.05ms] runs [4.0] rows [42] a frame)
[idle]:         9ms   0.02ms a frame  camera_underwater_system (cpu [0.04ms] runs [2.0] rows [2] a frame)
[idle]:         8ms   0.02ms a frame  camera_render_ui_system (cpu [0.02ms] runs [1.0] rows [1] a frame)
[idle]:       132ms   0.36ms a frame  the other [296] systems that ran (of [651])
[idle]: parts, ms (runs) a frame:
[idle]: modules, ms a frame: render_cameras [0.43], lights3 [0.24], sdl [0.17], rendering [0.09], voxel_terrains [0.03], chunks3 [0.02], npcs [0.02], layouts [0.02], streaming [0.02], transforms2 [0.02], inputs [0.02], vodes3 [0.01],
[idle]: 1% lows, [3] frames at [3.7ms]: camera_render3_system [0.40ms], app_gpu_end_system [0.22ms], chunk_gpu_render_system [0.10ms], viewport_clear_system [0.08ms],
[idle]: frame [495] [3.80ms]: systems [2.03ms] (gpu waits in them [0.02ms]) flecs [2.91ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [0.88ms]) between frames [0.89ms] (the profiler [0.86ms] the test [0.00ms]); tables made [0.0] commands [1] observer calls [0]
[idle]: frame [495]'s systems: camera_render3_system [0.41ms], app_gpu_end_system [0.20ms], chunk_gpu_render_system [0.10ms], viewport_clear_system [0.08ms], chunk_gpu_transparent_render_system [0.04ms], camera_underwater_system [0.04ms], camera_render_ui_system [0.03ms], layout_system [0.03ms], sdl_events_system [0.02ms], characters_can_spawn_system [0.02ms],
[idle]: frame [444] [3.65ms]: systems [1.94ms] (gpu waits in them [0.02ms]) flecs [2.78ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [0.84ms]) between frames [0.87ms] (the profiler [0.84ms] the test [0.00ms]); tables made [0.0] commands [1] observer calls [0]
[idle]: frame [444]'s systems: camera_render3_system [0.41ms], app_gpu_end_system [0.26ms], chunk_gpu_render_system [0.10ms], viewport_clear_system [0.07ms], chunk_gpu_transparent_render_system [0.04ms], camera_render_ui_system [0.03ms], camera_underwater_system [0.03ms], sdl_events_system [0.02ms], chunk_frustum_system [0.02ms], layout_system [0.02ms],
[idle]: frame [519] [3.57ms]: systems [1.85ms] (gpu waits in them [0.02ms]) flecs [2.68ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [0.82ms]) between frames [0.89ms] (the profiler [0.86ms] the test [0.00ms]); tables made [0.0] commands [1] observer calls [0]
[idle]: frame [519]'s systems: camera_render3_system [0.38ms], app_gpu_end_system [0.20ms], chunk_gpu_render_system [0.09ms], viewport_clear_system [0.08ms], characters_can_spawn_system [0.05ms], camera_underwater_system [0.04ms], chunk_gpu_transparent_render_system [0.04ms], transform2_children_system [0.03ms], camera_render_ui_system [0.03ms], layout_system [0.03ms],
[screenshot]: [1] frames, fps [37.7] (the game alone [40.0]) 1% low [37.7], median [26.54ms], over 33ms [0], over 100ms [0], slowest [27ms]
[screenshot]: an average frame [26.54ms]: systems [24.20ms] (gpu waits in them [2.36ms]) flecs [24.95ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [0.76ms]) between frames [1.58ms] (the profiler [0.85ms] the test [0.70ms]); tables made [0.0] commands [1] observer calls [0]
[screenshot]:        22ms  22.50ms a frame  app_gpu_end_system (cpu [22.50ms] runs [1.0] rows [0] a frame)
[screenshot]:         0ms   0.44ms a frame  camera_render3_system (cpu [0.76ms] runs [2.0] rows [2] a frame)
[screenshot]:         0ms   0.10ms a frame  chunk_gpu_render_system (cpu [1.23ms] runs [32.0] rows [2490] a frame)
[screenshot]:         0ms   0.08ms a frame  viewport_clear_system (cpu [0.08ms] runs [1.0] rows [0] a frame)
[screenshot]:         0ms   0.04ms a frame  chunk_gpu_transparent_render_system (cpu [0.07ms] runs [4.0] rows [42] a frame)
[screenshot]:         0ms   0.03ms a frame  camera_underwater_system (cpu [0.05ms] runs [2.0] rows [2] a frame)
[screenshot]:         0ms   0.03ms a frame  camera_render_ui_system (cpu [0.03ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.03ms a frame  layout_system (cpu [0.03ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.02ms a frame  sdl_events_system (cpu [0.02ms] runs [1.0] rows [0] a frame)
[screenshot]:         0ms   0.02ms a frame  transform2_children_system (cpu [0.02ms] runs [1.0] rows [1] a frame)
[screenshot]:         0ms   0.43ms a frame  the other [240] systems that ran (of [651])
[screenshot]: parts, ms (runs) a frame:
[screenshot]: modules, ms a frame: sdl [22.52], render_cameras [0.47], lights3 [0.18], rendering [0.10], voxel_terrains [0.04], layouts [0.03], npcs [0.03], chunks3 [0.03], transforms2 [0.02], rendering3 [0.02], streaming [0.02], inputs [0.02],
[screenshot]: 1% lows, [1] frames at [26.5ms]: app_gpu_end_system [22.50ms], camera_render3_system [0.44ms], chunk_gpu_render_system [0.10ms], viewport_clear_system [0.08ms],
[screenshot]: frame [530] [26.54ms]: systems [24.20ms] (gpu waits in them [2.36ms], longest [pixels readback] [2.34ms]) flecs [24.95ms] (syncs [10.0] merges [0.00ms] observers [0.00ms] rematch [0.00ms] its own [0.76ms]) between frames [1.58ms] (the profiler [0.85ms] the test [0.70ms]); tables made [0.0] commands [1] observer calls [0]
[screenshot]: frame [530]'s systems: app_gpu_end_system [22.50ms], camera_render3_system [0.44ms], chunk_gpu_render_system [0.10ms], viewport_clear_system [0.08ms], chunk_gpu_transparent_render_system [0.04ms], camera_underwater_system [0.03ms], camera_render_ui_system [0.03ms], layout_system [0.03ms], sdl_events_system [0.02ms], transform2_children_system [0.02ms],
[stream]: [203] frames, fps [148.8] (the game alone [204.3]) 1% low [51.7], median [6.37ms], over 33ms [0], over 100ms [0], slowest [19ms]
[stream]: an average frame [6.72ms]: systems [4.29ms] (gpu waits in them [0.02ms]) flecs [4.87ms] (syncs [10.0] merges [1.30ms] observers [0.68ms] rematch [0.00ms] its own [-0.71ms]) between frames [1.84ms] (the profiler [0.66ms] the test [1.16ms]); tables made [0.9] commands [225] observer calls [1730]
[stream]:        93ms   0.46ms a frame  chunk_mesh_transition_system (cpu [0.46ms] runs [0.9] rows [1] a frame)
[stream]:        86ms   0.42ms a frame  chunk_gpu_mesh_system (cpu [0.87ms] runs [8.1] rows [256] a frame)
[stream]:        84ms   0.41ms a frame  camera_render3_system (cpu [0.74ms] runs [2.0] rows [2] a frame)
[stream]:        46ms   0.22ms a frame  chunk_gpu_grid_system (cpu [5.43ms] runs [63.2] rows [112] a frame)
[stream]:        32ms   0.16ms a frame  app_gpu_end_system (cpu [0.16ms] runs [1.0] rows [0] a frame)
[stream]:        28ms   0.14ms a frame  light_flood_system (cpu [1.47ms] runs [162.9] rows [1735] a frame)
[stream]:        15ms   0.07ms a frame  viewport_clear_system (cpu [0.07ms] runs [1.0] rows [0] a frame)
[stream]:        14ms   0.07ms a frame  chunk_gpu_fade_out_render_system (cpu [0.21ms] runs [6.9] rows [905] a frame)
[stream]:        12ms   0.06ms a frame  town_map_system (cpu [0.11ms] runs [32.0] rows [248] a frame)
[stream]:        12ms   0.06ms a frame  chunk_gpu_mesh_count_system (cpu [0.15ms] runs [33.5] rows [3090] a frame)
[stream]:        12ms   0.06ms a frame  chunk_gpu_render_system (cpu [0.92ms] runs [94.0] rows [2415] a frame)
[stream]:         9ms   0.04ms a frame  landfill_chunk_system (cpu [0.56ms] runs [6.4] rows [9] a frame)
[stream]:       133ms   0.66ms a frame  the other [296] systems that ran (of [651])
[stream]: parts, ms (runs) a frame: transition_collect [0.068] (57.4), transition_materials [0.231] (57.4), transition_plan_matches [0.087] (112.8), transition_prepare [0.039] (20.9), transition_commit [0.139] (13.3),
[stream]: modules, ms a frame: lights3 [1.58], render_cameras [0.43], sdl [0.18], rendering [0.09], towns [0.07], chunks3 [0.07], heights [0.06], voxel_terrains [0.04], vodes3 [0.03], npcs [0.02], inputs [0.02], layouts [0.02],
[stream]: 1% lows, [2] frames at [19.3ms]: light_flood_system [2.26ms], light_beam_system [1.36ms], town_map_system [1.04ms], chunk_gpu_grid_system [0.25ms], camera_render3_system [0.24ms],
[stream]: frame [538] [19.45ms]: systems [8.92ms] (gpu waits in them [0.02ms]) flecs [18.48ms] (syncs [10.0] merges [8.87ms] observers [6.44ms] rematch [0.00ms] its own [0.69ms]) between frames [0.97ms] (the profiler [0.94ms] the test [0.00ms]); tables made [39.0] commands [800] observer calls [11386]
[stream]: frame [538]'s systems: light_flood_system [2.20ms], light_beam_system [1.15ms], town_map_system [0.92ms], chunk_gpu_grid_system [0.49ms], camera_render3_system [0.48ms], chunk_gpu_mesh_system [0.39ms], voxel_octree_optimize_system [0.36ms], chunk_mesh_transition_system [0.32ms], app_gpu_end_system [0.25ms], chunk_mesh_spawn_system [0.17ms],
[stream]: frame [539] [19.25ms]: systems [11.01ms] (gpu waits in them [0.02ms]) flecs [18.28ms] (syncs [10.0] merges [6.67ms] observers [4.29ms] rematch [0.00ms] its own [0.60ms]) between frames [0.96ms] (the profiler [0.94ms] the test [0.00ms]); tables made [9.0] commands [1063] observer calls [9941]
[stream]: frame [539]'s systems: light_flood_system [2.31ms], light_beam_system [1.56ms], town_map_system [1.16ms], camera_render3_system [0.49ms], chunk_mesh_transition_system [0.38ms], chunk_gpu_grid_system [0.38ms], chunk_gpu_mesh_system [0.35ms], app_gpu_end_system [0.24ms], light_node_reduce_system [0.24ms], voxel_octree_optimize_system [0.23ms],
[stream]: frame [543] [18.50ms]: systems [10.64ms] (gpu waits in them [0.02ms]) flecs [15.95ms] (syncs [10.0] merges [6.18ms] observers [4.45ms] rematch [0.00ms] its own [-0.86ms]) between frames [2.55ms] (the profiler [0.92ms] the test [1.60ms]); tables made [5.0] commands [1040] observer calls [10478]
[stream]: frame [543]'s systems: light_flood_system [1.27ms], chunk_mesh_transition_system [0.59ms], chunk_gpu_mesh_system [0.57ms], chunk_gpu_grid_system [0.51ms], camera_render3_system [0.44ms], town_map_system [0.39ms], app_gpu_end_system [0.22ms], viewport_clear_system [0.11ms], chunk_border_heal_system [0.10ms], chunk_mesh_spawn_system [0.09ms],
```
