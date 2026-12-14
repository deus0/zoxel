# Components

Declare a component at the top of `com/_.c` (`zoxc_*`), register it in the module's components function (`zoxd_*`).

```c
// src/beacons/com/_.c
zox_tag(Beacon);              // a kind of thing: a tag
zox_tag(BeaconLit);           // a state: a tag, added and removed (not a byte to compare)
zox_tag(BeaconLink);          // a link: one entity pointing at another
zoxc_float(GlowRange);        // a value: one value each

void zox_components_beacons(ecs* world) {
    zoxd_tag(Beacon);
    zoxd_tag(BeaconLit);
    zoxd_nf_link(BeaconLink);
    zoxd_float(GlowRange);
}
```

Use them:

```c
zox_add(e, BeaconLit);                          // a tag
zox_setv(e, GlowRange, 4);                      // a value
const float range = zox_getv(e, GlowRange);
zox_setv(e, DistanceFade, ((float2) { 8, 12 }));   // a struct value: in brackets
zox_link(world, player, BeaconLink, e);         // a link, cleaned up when e is deleted
const entity beacon = zox_get_link(world, player, BeaconLink);
```

- PascalCase names for what the data is (`GlowRange`), not what uses it
- reuse before adding: core's `Target`, `Count`, `Color`, `Position3D` with a tag for meaning
- a type is a tag, a pointer at an entity is a link (never a raw `entity` field), no hashmaps over entities
- in queries from another module, name the module: `[in] beacons.GlowRange`

Real: [src/towns/com/_.c](../../src/towns/com/_.c), [src/ui/elements3/com/_.c](../../src/ui/elements3/com/_.c)
(`DistanceFade`). More: [coding_standards.md](../engine/coding_standards.md#components).
