# Events and observers

Entering range adds `BeaconLit`. A state tag already supplies an edge for a one-time reaction. Leave it
on the beacon until the [range system](systems.md) detects departure. Here each arrival creates a short
pulse entity. A visual effect can consume its color and lifetime.

```c
// src/beacons/eve/_.c
static void beacon_lit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity beacon = it->entities[i];
        const entity pulse = zox_new();
        zox_set_parent_non_fragment(world, pulse, beacon);
        zox_setv(pulse, Color, zox_getv(beacon, Color));
        zox_setv(pulse, DestroyInTime, 0.25f);
    }
}

void zox_events_beacons(ecs* world) {
    zox_on_add(beacon_lit_event, [none] beacons.Beacon, [none] beacons.BeaconLit);
}
```

An add fires when the matching tag appears. Adding an existing tag again produces no new edge. Ensure the
other query terms and input data exist before emitting it. An observer can receive a batch, so handle every row.

## Choose the lifetime

- For “this value changed”, set it before adding core `Dirty`. Core clears that tag each frame.
  A [slider](settings.md) can therefore update on consecutive frames. Several adds while present coalesce.
- For a notification with its own meaning, declare `zox_tag(TownLeft)` and register `zoxd_nf_tag(TownLeft)`
  in its owner. Emit it at the actual departure. The owner removes the notification so it can fire again.
  Other modules observe it independently. See [Towns](../../src/towns/sys/in_town.c) and
  [game reactions](../../gam/zoxel/eve/_.c).
- For expensive work, queue a regular work tag consumed by a threaded system. For a transition requested
  during its own callback, store a pending target and let the owner apply and remove it on a later pass.
- For a component that changes on thousands of entities at once and matters to a few: no event tag. Write it in
  place and call `zox_modified`; each module's observer on its set (`EcsOnSet`) adds that module's work tag to the
  entities with work. See the chunk's `RenderDistance` ([stream](../../src/terrains/voxel/sys/stream.c),
  [vodes](../../src/vodes/vodes3/sys/lods.c), measured in [experiments](../engine/experiments.md)).

Worker commands trigger observers when merged. Keep reactions short. See [states and costs](../engine/states.md)
and [cleanup on removal](hierarchy.md).
