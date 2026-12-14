# Instances

An instance is an entity made from a prefab: it starts with all the prefab's components, then sets its own values.

```c
// src/beacons/ins/beacon.c
entity spawn_beacon(ecs* world, entity prefab, entity parent, float3 position, color glow) {
    zox_instance(prefab);                   // entity e, an instance of prefab
    zox_name("beacon");
    zox_set_parent(world, e, parent);
    zox_setv(e, Position3D, position);
    zox_setv(e, Color, glow);
    return e;
}
```

Called with the prefab, so variants and realm kinds use the same function:

```c
const entity beacon = spawn_beacon(world, prefab_big_beacon, town, position, realm_color(world, realm, theme_pick_magic));
```

Or inline, without a function: `const entity e = zox_ins(world, prefab_beacon);`

- set only what differs: a set doesn't move the entity, an add does
- a spawn is deferred: its values can't be read back this frame, pass on what you already have
- put an event tag on the entity set up last ([events.md](events.md)), its observers see the rest ready
- the parent: `zox_set_parent_non_fragment` when many parents spawn children (fewer tables,
  [engine/spawning.md](../engine/spawning.md))

Real: `spawn_xr_controller` in [src/xr/pre/controller.c](../../src/xr/pre/controller.c), `spawn_marker` in
[src/markers/ins/marker.c](../../src/markers/ins/marker.c).
