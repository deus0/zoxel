# Systems and Phases

How a frame runs: systems in phases, in order. See [architecture.md](architecture.md) for systems vs events.

## A frame

Zoxel runs its own pipeline of phases ([src/_/flecs/dat/pipelines.c](../../src/_/flecs/dat/pipelines.c)), each after
the one before:

| Phase | What runs there |
|---|---|
| `zoxp_dbg_begin` | debug, start of the frame (the profiler's, wrapped round the rest: src/_/profile/dat/phases.c) |
| `zoxp_begin` | the frame begun: sdl events, the xr frame |
| `zoxp_spawn` | spawning: characters, ui, chunks' npcs, stats (`zoxp_inputs_extract` too), includes threaded work |
| `zoxp_gpu_upload` | meshes and textures to the gpu, main thread |
| `zoxp_octree_write` | voxel octrees written (blocks placed, terrain generated) |
| `zoxp_octree_read` | octrees read (chunk sides, lights), no barrier, see [thread_safety.md](thread_safety.md) |
| `zoxp_update` | state and update (`zoxp_state`, `zoxp_initialize`, `zoxp_files`, inputs) |
| `zoxp_post_update` | the end of the update, in its run: saves written (`zoxp_save`), who may touch whom looked for |
| `zoxp_contacts` | after a barrier: what bodies do to each other, every push of the frame in |
| `zoxp_physics` | after a barrier: movement (`zoxp_load`), see [physics.md](../modules/physics.md) |
| `zoxp_follow` | what follows moved bodies: trails, ik targets, orbit cameras, after a barrier as are the next five |
| `zoxp_locals` | local transforms placed: ui layouts, ik solves |
| `zoxp_bodies` | bones as bodies on their joints, after every pose (bones/sys/bodies.c) |
| `zoxp_hierarchy` | local to world transforms, down the hierarchy |
| `zoxp_billboards` | billboards face the camera |
| `zoxp_matrices` | world transforms to matrices |
| `zoxp_cameras` | view and projection matrices |
| `zoxp_render` | drawing, main thread |
| `zoxp_end` | time, presenting the frame (`zoxp_time`, `zoxp_render_end`), main thread: one run with `zoxp_render` |
| `zoxp_cleanup` | removing states, destroying (`zoxp_reset`, `zoxp_remove`, `zoxp_destroy`, `zoxp_inputs_reset`) |
| `zoxp_writable` | the frame's writable world steps (saves' identify, the player's journal), immediate |
| `zoxp_dbg_end` | debug, end of the frame |

The aliases (`zoxp_state` is `zoxp_update` and so on) are names for what a system does, use them.

- [Core cleanup](../../src/_/sys/_.c) converts `PreInitialize` to `Initialize` and `Refresh` to `Update`.
  `Initialize` and `Update` are removed on a later cleanup pass. Another `Refresh` preserves `Update`.
- `Dirty` has its own removal observer. See [events](../patterns/events.md) for repeatable transitions
  and [phase selection](../patterns/systems.md) for the difference between order and synchronization.

## Audit (2026-12-19)

Active systems by phase in a game (`tst pipeline_syncs`), main thread `[1]`, immediate `[!]`, the merges each
ends with. 13 merges in tests, 12 in games (`zox_tst_system` is test only).

| Phase | Systems | Main thread | Merges | For |
|---|---|---|---|---|
| `zoxp_dbg_begin`, `zoxp_begin` | 5 | all | | test frame, sdl events, xr frame begin |
| `zoxp_spawn` | 108 | all | | spawning, inputs, realm data, sounds |
| `zoxp_gpu_upload` | 16 | all | 1 | meshes, textures to the gpu: ends the frame's first main thread run |
| `zoxp_octree_write`, `zoxp_octree_read` | 11 | | | terrain, lights (octrees locked, no barrier) |
| `zoxp_update` | 177 | | | state, update, ui, inputs to movement |
| `zoxp_physics` | 15 | | | gravity, collisions, saves' journal |
| 6 barriers (`*_sync`) | 12 | | 6 | the transform chain, one merge each |
| `zoxp_follow` .. `zoxp_matrices` | 19 | | | ik, layouts, bodies, hierarchy, billboards, matrices |
| `zoxp_cameras` | 4 | 3 | 1 | view matrices; its main thread lights' transitions start the render run |
| `zoxp_render`, `zoxp_end` | 15 | all | 1 | drawing, time, present |
| `zoxp_cleanup` | 28 | | 1 | resets, destroys |
| `zoxp_writable` | 2 | `[!]` | 2 | saves' writable world steps (identify, the player's journal) |
| `zoxp_dbg_end` | 1 | `[!]` | 1 | tests |

- Main thread systems are all in runs together, none between multi threaded ones (`lint_systems` clean).
- `zoxp_end` before `zoxp_cleanup`: render and end are one main thread run (14 merges to 13).
- The rest are structural: 6 barriers, one main thread run per side of the multi threaded work, one per
  immediate system (flecs gives each its own op). The two saves' immediate systems stay apart, a shared hook
  would be harder to follow and debug.
- `zoxp_billboards` stays a barrier step: folded into `zoxp_matrices`, a billboard writes its subtree's matrices
  and the matrix systems must skip it; a `!ElementBillboard(self|up)` term in multi threaded systems crashed
  (flecs' up traversal cache isn't thread safe), a tag on the subtree would be another state to keep.

## Kinds of systems

Registered in a module's `sys/_.c` with a query (see [coding_standards.md](coding_standards.md#system-files)):

| Macro | Runs | Use for |
|---|---|---|
| `zox_system` | on worker threads, deferred | most work |
| `zox_system_1` | on the main thread, deferred | creation, GPU calls and other main-thread requirements. A deferred delete alone can run on a worker |
| `zox_system_immediate` | main thread, not deferred | bulk spawning (`zox_bulk_spawn`), rarely |

- **Deferred** systems queue structural changes for the next merge. Field writes through output pointers
  happen in place. Adjacent phases may share one worker group.
- **Immediate** systems force synchronization and use `zox_sys_world2()` for the writable world.
  Use them when the operation requires immediate results, as in [identity assignment](../../src/saves/sys/identify.c).
  Changing a spawn system to immediate once changed pause menu ordering.
- [Profiling](../howto/profiling.md) measures system spans across workers. Check actual merges with
  `bash bsh/tst.sh pipeline_syncs`. See [thread safety](thread_safety.md).

## Doing less a frame

- `zox_sys_budget(name, ms)`: a time budget per worker a frame, the rest waits for the next frame, at least one
  item always runs (`chunk_sides_system`). Better than counting processed items.
- A spawner's cost is mostly after it (the merge, the observers), so a time budget there doesn't measure it,
  see [spawning.md](spawning.md).

## Finding slow frames

- `--profile`: every frame over 25ms is logged with its systems, merges, observers, commands, tables made, the
  components moved most and the prefabs spawned most.
- `bash bsh/tst.sh perf_stream`: crossing chunks, the slowest frames and systems, `tables_stream`: the tables made.
