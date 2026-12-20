# Instances

Pass a prefab into the spawn function so a base kind, a larger variant and a [realm definition](realms.md)
all use the same initialization path.

```c
// src/beacons/ins/beacon.c
entity spawn_beacon(ecs* world, entity prefab, entity parent, float3 position, color glow) {
    zox_instance(prefab);
    zox_name("beacon");
    zox_set_parent(world, e, parent);
    zox_setv(e, Position3D, position);
    zox_setv(e, Color, glow);
    return e;
}
```

`zox_instance` declares `e`. Use `zox_ins(world, prefab)` when choosing the local name yourself.
The instance keeps the prefab's `GlowRange`. Set values that differ and connect it to its owner and subject.

```c
// Given a town, world position, color and the character to watch.
const entity beacon = spawn_beacon(world, prefab_big_beacon, town, position, glow);
zox_link(world, town, BeaconLink, beacon);
zox_link(world, beacon, CharacterLink, character);
```

In deferred code you can queue links using the new handle immediately. Read back components and generated
children **after the merge**. Pass known values to further setup, or emit a readiness event on the last
entity configured. A separate entity's earlier observer may run before this one's setup lands.

See [marker placement](../../src/markers/ins/marker.c), [instance wrappers](../../src/_/flecs/mcr/instance.c)
and [ownership](hierarchy.md).
