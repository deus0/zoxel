# Prefabs

Put the common shape of an entity on its prefab. This gives the range system the fields it expects and
avoids table moves when initializing existing components. A larger beacon only changes the range.

```c
// src/beacons/pre/beacon.c
entity prefab_beacon;
entity prefab_big_beacon;

entity spawn_prefab_beacon(ecs* world) {
    zox_prefab();
    zox_prefab_name("beacon");
    zox_add(e, Beacon);
    zox_setv(e, GlowRange, 4.0f);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Color, ((color) { 255, 255, 255, 255 }));
    return e;
}

entity spawn_prefab_big_beacon(ecs* world) {
    zox_prefab_child(prefab_beacon);
    zox_prefab_name("big_beacon");
    zox_setv(e, GlowRange, 12.0f);
    return e;
}
```

```c
// src/beacons/pre/_.c
#include "beacon.c"

void zox_prefabs_beacons(ecs* world) {
    prefab_beacon = spawn_prefab_beacon(world);
    prefab_big_beacon = spawn_prefab_big_beacon(world);
}
```

`zox_prefab_child` creates a **variant**. It makes the entity a prefab before applying the base so the
base's non-fragmenting children propagate too. Use `zox_set_parent` for an actual child such as a slot.
Each [instance](instances.md) gets its own generated children. See the
[variant wrapper](../../src/_/flecs/mcr/instance.c) and [XR controller](../../src/xr/pre/controller.c).

## Persistent child slots

Give each concrete slot a stable scoped name under its owning prefab and link it to itself with
`zox_link(world, child, SavePrefabSource, child)`. Siblings can share a base while keeping distinct paths.
[Slots](../../src/slots/ins/_.c) also marks them for identification. Replay matches each generated child
under the restored parent before assigning its persistent ID.

Keep published paths stable. Reordering definitions is safe. Removing a definition detaches its saved member
from the slot, retaining its ID and explicit changes while dropping obsolete defaults. An existing key that
cannot identify exactly one generated child stops replay. See [persistence](persistence.md) and
[prefab reconstruction](../modules/saves.md#prefab-tree-reconstruction).
