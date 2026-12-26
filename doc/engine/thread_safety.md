# Thread Safety

How systems share data across worker threads, where flecs makes them wait, and how octrees are kept safe.
Learned chasing an intermittent segfault in `stream_npcs` (2026-11-12). See [systems.md](systems.md) for phases.

## How flecs runs systems on workers

- A multi threaded system (`zox_system`) is split across workers: each worker gets its share of the entities.
- The pipeline is cut into **ops**, runs of systems between merges. Inside an op each worker runs its share of
  every system in turn, **without waiting for the other workers between systems**. Worker 1 can be in system B
  while worker 2 is still in system A.
- Workers only wait for each other at a **merge** (sync point), where the deferred commands are applied.
- **Phases are not merges.** Two phases next to each other run in one op unless something makes a merge.

Flecs makes a merge (`flecs_pipeline_build` in flecs.c) when:

- execution switches between multi threaded and main thread systems (`zox_system` <-> `zox_system_1`)
- an immediate system runs (`zox_system_immediate`)
- a system reads (from a non `$this` source) a component another system wrote through commands

Writing a `[out]` component of the system's own entities (`$this`) never makes a merge.

Three facts systems in one op stand on:

- **One worker has a row.** Which worker gets an entity comes of its table's count and the worker's index alone, and tables don't change
  between merges. So every multi threaded system of an op that matches an entity runs it on the same worker, in order: systems
  that touch only the entity they walk, and what it alone owns, need no merge (a body's forces, step, then collision). Not so for
  an entity reached through a link, a parent or a query of its own, nor in a query with a non fragmenting term.
- **A set waits, a getm doesn't.** `zox_set`, `zox_setv`, adds and removes from a system land at the next merge; `zox_getm` writes in
  place. Taking a merge away makes every set that crossed it later.
- A multi threaded system with no terms runs on every worker: `if (zox_stage_index(world)) return;` leaves it to one (`loose3_system`).

## Seeing the merges

`bash bsh/tst.sh pipeline_syncs` logs the pipeline as it runs in game, a line per phase (wrapped), in
the test's `pipeline_syncs.log`. For example, a barrier appears between the write and wait systems.

```
zoxp_follow_sync: zoxp_follow_sync_write | zoxp_follow_sync_wait
```

- `|` is a merge, `[1]` a main thread system, `[!]` an immediate one, unmarked systems are multithreaded.
- A main-thread system between worker groups can add two merges. The test flags isolated systems,
  checks the merge limit (`zox_tst_pipeline_merges_max`) and verifies specific writer/reader pairs.
- How: `ecs_pipeline_stats_get(world, ecs_get_pipeline(world), &stats)`, `stats.systems` are the active systems
  in order with a 0 at each merge (needs `FLECS_STATS`, defined in src/defines.c).
- Test probe systems (`Tst*ProbeSystem`) run in `zoxp_render`, so tests have the game's pipeline.
- `ProgressTasks` (flecs script's async tasks, immediate, unused) is disabled in `zox_ecs`.

## Keeping merges few

- A merge waits for every worker and applies every queued command, the pipeline's slowest points.
- Keep main thread systems together: spawning in `zoxp_spawn`, gpu work in `zoxp_gpu_upload`, `zoxp_render`.
- **A system that doesn't need the main thread is multi threaded.** Main-thread work includes entity creation,
  gpu calls, and state shared outside flecs (sdl).
- A main thread system alone in a multi threaded phase splits it, 2 merges (listed by `pipeline_syncs`).
- An immediate system has a merge every frame, asked or not. One that works when asked is off till a tag's observer turns it on
  (`quest_handin_system`, `save_identify_system`, `character_journal_system`): the merge the tag lands at rebuilds the pipeline, so it
  runs that same frame if its phase is still to come. It turns itself off first, and on again for what has to wait
- Add a merge on purpose only as a barrier (below), and say why where it's registered.

A secondary query can hide a dependency from the scheduler. [Chunk culling](../../src/streaming/sys/_.c)
reads the cameras through a query of its own. [pipeline_syncs](../../src/_/flecs/tst/pipeline_syncs.c)
checks that the producer and consumer have a merge between them. Their planes are written in the same run, by another worker: it
works them out itself from what was settled before (place, turn, lens). Worked out twice, it spares a merge. The Invisible
tags it puts on a chunk and its meshes land at the merge that hands over to the main thread, before this frame's draws. See
[system examples](../patterns/systems.md).

### Barriers

`zox_phase_barrier(world, name, after)` (src/_/flecs/dat/pipelines.c) makes a phase where every worker finishes
the phases before it before any start the phases after, with **one merge and no main thread**:

- a writer system declares a staged write of the `ZoxSync` tag (`[out] ZoxSync()`, no source), the waiter after
  it reads `ZoxSync` on an entity that has it (`zox_sync`), flecs merges between them (the rule above)
- both empty and multi threaded: the systems either side stay multi threaded
- a main thread system as a barrier makes 2 merges, and the other cores wait while it runs

Barriers. `zoxp_contacts_sync` and `zoxp_physics_sync` (2026-12-26): a body is pushed through links in `zoxp_update` (its skeleton's
balance, its player's controls, a hit), by another worker than the one that steps it. The first has every push in before
what bodies do to each other is worked out from them, the second has that in before they step; without them a push from a slower
worker was a frame late or lost (tst `push_lands`, `loose_frame`). Then the transform chain (2026-11-12): physics ->
`zoxp_follow_sync` -> trails, ik targets -> `zoxp_locals_sync` -> 3D layouts, ik and bone bodies -> `zoxp_hierarchy_sync` -> hierarchy ->
`zoxp_billboards_sync` -> billboards -> `zoxp_matrices_sync` -> matrices. Each step reads what the one before
wrote. `trail_system`, `layout3_system`, `transform3_children_system` and `billboard_system` were main thread to be
those syncs (the 2026-09-18 crash fixes), now multi threaded: each root writes only its own subtree (the roots
with parents are chunks, under the app, which has no transform).

Bone bodies (`zoxp_bodies`) have no barrier (2026-12-26): what poses a near body's bones in `zoxp_locals` walks the
skeletons, as they do, so one worker poses a skeleton's limbs and then turns its bones (tst `pose_frame`). A system that poses
bones by anything else (its limbs, a camera) runs on another worker and races them: XR's head does, so it has a merge of its
own, on with a headset (`xr_head_sync_system`, tst `xr_head_frame`).


## Octrees

Octrees (`VoxelNode`) are pointer trees: a write can open (allocate) or close (free) nodes, a reader walking it
at the same time can follow a freed pointer, a segfault.

- **Phases:** writes in `zoxp_octree_write`, reads in `zoxp_octree_read`, with no barrier between them: every
  reader and writer locks the octrees it touches. A lock only makes the cores on the same octree wait, a barrier
  makes them all wait. (`zoxp_octree_sync` was a barrier there until every octree system locked, 2026-11-12.)
- **Readers share, a writer is alone** (2026-12-24): `spin_lock_read` lets every reader in together, `spin_lock` waits for them
  all and keeps them out (src/_/flecs/fun/spinlock_inline.c, tst spinlock_threads). Reading under a read lock and writing under it
  is the race again: a function that opens, closes or sets a node takes `spin_lock`.
- **Locks:** `VoxelNodeLock` (one per octree), helpers in src/chunks/chunks3/fun/locks.c, `zox_octree_lock(world, e)` finds it
  (NULL if none):

  | | Read | Write |
  |---|---|---|
  | one | `zox_octree_read_begin/end` | `zox_octree_lock_begin/end` |
  | a chunk and its neighbors | `zox_read_voxel_trees`, `zox_octree_locks_read_end` | `zox_lock_voxel_trees`, `zox_unlock_voxel_trees` |
  | a list | `zox_octree_locks_read_begin/end` | |

  Several are taken in address order, readers' too, so none wait for each other for ever. Not reentrant: never lock one you hold.
- **Readers** (2026-11-12): chunk colors (and neighbors), chunk sides, vox lod and skeleton meshes
  (`build_vox_mesh_at_depth`, the vox), raycasts (the chunk or vox walked, one per call, nested block vox calls
  hold their own), terrain collisions (a body's chunks while it moves), inside block,
  frustum and vodes lod walks, vox textures, smooth and dark
  lights, dungeon expansion's checks.
- **Writers lock:** around their writes, the `write_lock_VoxelNode` markers they had: model generation, model
  nodes (fill, paint), landfill, caves, vegetation, town walls, combine (its parts read locked first, let go before its own),
  clone (and its source, address order), vodes
  remove and despawn, chunk load, the voxel update queue, the optimizer, light flood and beam.
- A new octree system locks too, or the octrees race again: a crash, not a stale read.
- **Main thread systems** (`zox_system_1`) run alone in their op, any octree access there is safe.

### Known risks (2026-11-12)

- `chunk3_load_system` (`zoxp_physics`) and `landfill_chunk_system` (`zoxp_octree_write`) both write new chunks
  in one op, both locked. Moving the load into the write phase would race landfill's deferred
  `GenerateLandfill` (which runs first), not the octree.
- Spinlocks spin: a long write (a model generating) keeps the readers of that model's octree spinning. Snapshots
  (copy under the lock, work after) would shorten reads if it shows in profiles.

## Rules

- Lock every octree you read or write (`zox_octree_lock`), a read lock to read it, only for the walk, never across frames
  or while holding another (take several at once, in address order: the table above).
- Other spinlocks too (a chunk's `ChunkEntities` lock): never take an octree lock while holding one, copy out what you
  need and let it go first. npc sight walked lines under it while a raycast held an octree and wanted it: a deadlock
  (2026-11-21, tst stream_npcs hung once a merge between the two systems went).
- Write octrees in `zoxp_octree_write` where you can, read them in `zoxp_octree_read` or later.
- Never keep octree pointers across frames.
- Spawning, deleting, adding or removing components from workers is deferred (commands), safe. Reading another
  entity's component on a worker is safe if nothing writes it in that op.
- Run `pipeline_syncs` after changing phases or making a system main thread.
