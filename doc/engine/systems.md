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
| `zoxp_follow` | what follows moved bodies: trails, ik targets, orbit cameras, after a barrier |
| `zoxp_locals` | after a barrier: local transforms placed, ui layouts, ik solves |
| `zoxp_bodies` | bones as bodies on their joints, after every pose, by the worker that posed them (bones/sys/bodies.c) |
| `zoxp_hierarchy` | after a barrier: local to world transforms, down the hierarchy |
| `zoxp_billboards` | after a barrier: billboards face the camera |
| `zoxp_matrices` | after a barrier: world transforms to matrices |
| `zoxp_cameras` | view and projection matrices, chunks culled |
| `zoxp_render` | drawing, main thread |
| `zoxp_end` | time, presenting the frame (`zoxp_time`, `zoxp_render_end`), main thread: one run with `zoxp_render` |
| `zoxp_cleanup` | removing states, destroying (`zoxp_reset`, `zoxp_remove`, `zoxp_destroy`, `zoxp_inputs_reset`) |
| `zoxp_writable` | the frame's writable world steps (saves' identify and the player's journal when asked for, the pals'), immediate |
| `zoxp_dbg_end` | debug, end of the frame |

The aliases (`zoxp_state` is `zoxp_update` and so on) are names for what a system does, use them.

- [Core cleanup](../../src/_/sys/_.c) converts `PreInitialize` to `Initialize` and `Refresh` to `Update`.
  `Initialize` and `Update` are removed on a later cleanup pass. Another `Refresh` preserves `Update`.
- `Dirty` has its own removal observer. See [events](../patterns/events.md) for repeatable transitions
  and [phase selection](../patterns/systems.md) for the difference between order and synchronization.

## Audit (2026-12-26)

Active systems by phase in a game (`tst pipeline_syncs`), and the merges each ends with. 13 merges in tests, 12 in games
(`zox_tst_system` is test only), one more with a headset, and one more on a frame that gives IDs or loads or saves the
player's character.

| Phase | Systems | Main thread | Merges | For |
|---|---|---|---|---|
| `zoxp_dbg_begin`, `zoxp_begin` | 6 | all | | test frame, sdl events, xr frame begin |
| `zoxp_spawn` | 126 | all | | spawning, inputs, realm data, sounds |
| `zoxp_gpu_upload` | 16 | all | 1 | meshes, textures to the gpu: ends the frame's first main thread run |
| `zoxp_octree_write`, `zoxp_octree_read` | 14 | | | terrain, lights (octrees locked, no barrier) |
| `zoxp_update`, `zoxp_post_update` | 174 | | | state, update, ui, inputs to movement, saves' journals |
| `zoxp_contacts` | 1 | | | loose bodies solved, one worker |
| `zoxp_physics` | 12 | | | gravity, movement, collisions |
| 7 barriers (`*_sync`) | 14 | | 7 | two round the contacts, five in the transform chain ([thread_safety.md](thread_safety.md)) |
| `zoxp_follow` .. `zoxp_matrices` | 34 | | | ik, layouts, bodies, hierarchy, billboards, sounds, matrices |
| `zoxp_cameras` | 7 | 5 | 1 | view matrices, culling; its main thread systems start the render run |
| `zoxp_render`, `zoxp_end` | 15 | all | 1 | drawing, time, present |
| `zoxp_cleanup` | 39 | | 1 | resets, destroys |
| `zoxp_writable` | 1 | `[!]` | 1 | the pals' journals; saves' identify and the player's journal are off till asked for |
| `zoxp_dbg_end` | 1 | `[!]` | 1 | tests |

- Main thread systems are all in runs together, none between multi threaded ones (`lint_systems` clean).
- What a merge is for, asked of each (17 to 13): culling works out its frustums itself, so it's threaded beside the cameras; an
  immediate system with nothing asked of it is off (a tag's observer turns it on, the same frame); a skeleton's worker
  poses its limbs and turns its bones. The two round the contacts were there by accident and are needed, so they're barriers now.
- The pals' journals look at their slots a few times a second, so theirs stays.
- `zoxp_end` before `zoxp_cleanup`: render and end are one main thread run.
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
