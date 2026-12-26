# Systems and phases

A beacon tracks one character. Movement can change the answer every frame, so a system computes range.
Only the transition changes `BeaconLit`. An [observer](events.md) can react to that edge.

```c
// src/beacons/sys/glow.c
void beacon_glow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(GlowRange);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(GlowRange, range);
        const entity character = zox_get_link(world, e, CharacterLink);
        const Position3D* other = character ? zox_get(character, Position3D) : NULL;
        const byte inside = other && float3_distance(position->value, other->value) <= range->value;
        if (inside && !zox_has(e, BeaconLit)) {
            zox_add(e, BeaconLit);
        } else if (!inside && zox_has(e, BeaconLit)) {
            zox_remove(e, BeaconLit);
        }
    }
    zox_sys_on_end();
} zoxd_system(beacon_glow_system);
```

```c
// src/beacons/sys/_.c
#include "glow.c"
#include "spawn.c"

void zox_systems_beacons(ecs* world) {
    zox_system(beacon_glow_system, zoxp_follow,
        [in] transforms3.Position3D,
        [in] beacons.GlowRange,
        [none] beacons.Beacon);
    zox_system_1(beacon_spawn_system, zoxp_spawn,
        [in] transforms3.Position3D,
        [in] colorz.Color,
        [none] beacons.SpawnBeacon);
}
```

Fields are positional. Match `[in]` to `zox_sys_in` and `zox_sys_i`, writable fields to `zox_sys_out`
and `zox_sys_o`. Put `[none]` filters last. For `[in] ?module.Value`, check `Value_` before indexing
it. Taking `&Value_[i]` from a missing column can appear to succeed on later rows.

## Choose when a read is safe

Here the beacon is stationary and the character's position comes from physics. `zoxp_follow` runs after the
physics barrier. A child whose world position comes from hierarchy needs a later read. Check the actual
[phase definitions](../../src/_/flecs/dat/pipelines.c). Multiple names alias the same phase.

- `zox_system` splits rows across workers. Write the current row through its declared output. Scale rates
  by elapsed time. A direct field write changes memory in place. Queued structural changes become visible
  at a merge.
- Ordering two systems or phases alone does not synchronize workers. Check the writer for **every** read
  through a link, parent or secondary query. Flecs cannot infer those accesses from the main query.
- Reserve `zox_system_1` for work requiring the main thread, typically [spawning](spawning.md) or graphics
  calls. A tag that triggers a later spawn can be added by a worker. Check `bash bsh/tst.sh pipeline_syncs`
  for the actual merge and the cost of a new boundary.

[Chunk culling](../../src/streaming/sys/_.c) reads the cameras through another query: where they are and their lens, settled
before the matrices' merge, not the planes another worker writes beside it. The [ordering check](../../src/_/flecs/tst/pipeline_syncs.c)
and [stationary view test](../../gam/zoxel/world/tst/terrains/play_still.c) cover scheduling and visible output, [cull_frame](../../src/streaming/tst/cull_frame.c) both on bare chunks.
See [thread safety](../engine/thread_safety.md) for shared buffers and octrees.

## When to split a system into stages

A long job split into stages (each a system with its own tag, a step a frame) costs table moves and complexity.
Split only when it halves a big chunky system or better: if one stage would still hold most of the work, keep it
whole and make that work cheaper instead. Profile the stages first (doc/howto/profiling.md).
