# Spawning

When a town needs a beacon, give it `Position3D`, a `Color` and a `CharacterLink` to the subject first.
Add `SpawnBeacon` once to request creation. The tag selects just the towns with pending work. The
[registration](systems.md) uses `zox_system_1` in `zoxp_spawn` because this callback creates instances.

```c
// src/beacons/sys/spawn.c
void beacon_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Color);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Color, glow);
        if (!zox_get_link(world, e, BeaconLink)) {
            const entity beacon = spawn_beacon(world, prefab_beacon, e, position->value, glow->value);
            const entity character = zox_get_link(world, e, CharacterLink);
            zox_set_link(world, beacon, CharacterLink, character);
            zox_link(world, e, BeaconLink, beacon);
        }
        zox_remove(e, SpawnBeacon);
    }
    zox_sys_on_end();
} zoxd_system(beacon_spawn_system);
```

The town's link prevents a repeated request from making a second child. A missing character leaves the beacon
unlit. The producer can link a subject later. A main-thread system still defers commands. Avoid reading
back the child immediately. See [instances](instances.md).

Use an [observer](events.md) for a small one-off reaction. A spawn pass is useful for queued work, especially
when a burst needs a frame budget. Leave unprocessed requests tagged and measure the merge as well as the
callback. See [world labels](../../src/stats/sys/world_labels.c) and [spawn costs](../engine/spawning.md).
