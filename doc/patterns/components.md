# Components and tags

Use a component for a value, a tag for membership and a [link](links.md) for a reference. First look for a
value with the same meaning and units. A beacon can reuse `Position3D` and `Color`. Its activation radius
gets one float. Derive distance from the two positions each time so movement cannot leave a stale copy.

```c
// src/beacons/com/_.c
zox_tag(Beacon);
zox_tag(BeaconLit);
zox_tag(BeaconLink);
zox_tag(SpawnBeacon);
zoxc_float(GlowRange);

void zox_components_beacons(ecs* world) {
    zoxd_tag(Beacon);
    zoxd_tag(BeaconLit);
    zoxd_nf_link(BeaconLink);
    zoxd_tag(SpawnBeacon);
    zoxd_float(GlowRange);
}
```

`Beacon` identifies the kind. `BeaconLit` lasts while the character is in range. `SpawnBeacon` marks
pending work on the town and comes off when consumed. Regular tags let systems select matching tables.
Use a non-fragmenting tag for a short-lived [notification](events.md) that only observers consume.

```c
// In a writable world, given an existing beacon.
zox_setv(beacon, GlowRange, 4.0f);
const float radius = zox_getv(beacon, GlowRange);
```

`zox_getv` assumes the component exists. For optional data, check the pointer returned by `zox_get`.
Store results of calls with side effects in a local before passing them to a macro that may evaluate an
argument twice. Wrap compound literals with commas in parentheses, as in [prefabs](prefabs.md).

See [town components](../../src/towns/com/_.c), [core values](../../src/_/com/_.c) and
[component conventions](../engine/coding_standards.md#generic-components-and-tags).
