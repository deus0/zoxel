# Systems

A system runs every frame over the entities its query matches. Use one for work that keeps going ("while X, keep
doing Y"); for "when X happens, do Y" use an [event](events.md).

```c
// src/beacons/sys/glow.c
// lights a beacon while a player's character is within its range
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
        const byte near = player_near(world, position->value, range->value);
        if (near && !zox_has(e, BeaconLit)) {
            zox_add(e, BeaconLit);
        } else if (!near && zox_has(e, BeaconLit)) {
            zox_remove(e, BeaconLit);
        }
    }
    zox_sys_on_end();
} zoxd_system(beacon_glow_system);
```

```c
// src/beacons/sys/_.c
#include "glow.c"

void zox_systems_beacons(ecs* world) {
    zox_system(
        beacon_glow_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] beacons.GlowRange,
        [none] beacons.Beacon
    );
}
```

- `zox_sys_on_begin()` first, `zox_sys_on_end()` last (the profiler; `tst lint_systems` checks)
- `[in]` read, `[out]` written, `[none]` only filters; `zox_sys_in` / `zox_sys_out` in the same order
- `zox_system` runs threaded; `zox_system_1` (main thread) only to spawn or delete ([spawning.md](spawning.md))
- pick the phase by what it does: `zoxp_update`, `zoxp_physics`, `zoxp_spawn`... ([engine/systems.md](../engine/systems.md))
- changes are deferred: what you add or set is seen after the phase's merge
- a tag for the work (`GenerateX`, added when needed, removed when done), not a state byte every entity is checked for

Real: [src/towns/sys/in_town.c](../../src/towns/sys/in_town.c).
