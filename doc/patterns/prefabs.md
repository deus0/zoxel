# Prefabs

A prefab is a template entity: what every one of a kind has. Instances copy it ([instances.md](instances.md)).

```c
// src/beacons/pre/beacon.c
entity prefab_beacon;

entity spawn_prefab_beacon(ecs* world) {
    zox_prefab();                           // entity e, a prefab
    zox_prefab_name("beacon");              // named prefab_beacon (debugging)
    zox_add(e, Beacon);
    zox_setv(e, GlowRange, 4);              // a default, instances set their own
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Color, ((color) { 255, 255, 255, 255 }));
    return e;
}
```

A variant of another prefab (all its parent's, plus its own):

```c
entity spawn_prefab_big_beacon(ecs* world) {
    zox_prefab_child(prefab_beacon);        // entity e, a prefab inheriting prefab_beacon
    zox_prefab_name("big_beacon");
    zox_setv(e, GlowRange, 12);
    return e;
}
```

Registered in `pre/_.c`, called from the import:

```c
// src/beacons/pre/_.c
#include "beacon.c"

void zox_prefabs_beacons(ecs* world) {
    prefab_beacon = spawn_prefab_beacon(world);
    prefab_big_beacon = spawn_prefab_big_beacon(world);
}
```

- prefabs carry structure (components, tags, children) once; instances only set what differs
- a realm's kinds are prefabs too: game content makes variants with realm data (colours from the realm's theme)
- give the prefab every component its instances get set later, so setting them doesn't move the instance between tables

Real: [src/xr/pre/controller.c](../../src/xr/pre/controller.c), [src/ui/elements3/pre/element3.c](../../src/ui/elements3/pre/element3.c).

## Persistent child slots

Give a prefab-owned child a stable, scoped ECS name and link its definition
to itself with `zox_link(world, child, SavePrefabSource, child)`. Use this
on the concrete slot under its owning prefab. Sibling slots can share a
reusable base and still have distinct source paths. Flecs copies the
relationship when it builds the instance. Saves uses the path to find the
child under its restored parent before assigning its persistent ID.

Keep published slot paths stable across prefab versions. Reordering sibling
definitions is safe. Removing the definition detaches its saved member from the
slot and retains the persistent ID and explicit saved changes. Default fields
from the obsolete definition are discarded. An existing slot key that fails
to identify exactly one generated child under its restored parent stops replay.
