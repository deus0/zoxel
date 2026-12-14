# Events

An event is a reaction: an observer runs once when a tag is added. Whatever makes the change adds the tag; each module
that cares observes it. No listener lists, no function pointer hooks, no system scanning for a change.

The event tag, non fragmenting (cheap: the entity doesn't move tables), removed by its own observer:

```c
// src/beacons/com/_.c
zox_tag(BeaconLitUp);     // event: a beacon just lit (beacon_glow_system), removed at the merge
// in zox_components_beacons:
    zoxd_nf_tag(BeaconLitUp);
```

The module doing the thing adds it:

```c
// beacon_glow_system, as it lights one
zox_add(e, BeaconLit);
zox_add(e, BeaconLitUp);
```

Observers, registered in `eve/_.c`:

```c
// src/beacons/eve/_.c
// BeaconLitUp lasts until the merge its observers run at
void beacon_lit_up_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], BeaconLitUp);
    }
}

void zox_events_beacons(ecs* world) {
    zox_on_add(beacon_lit_up_event, [none] beacons.BeaconLitUp);
}
```

Another module reacts to it, filtered by what it cares about:

```c
// gam/zoxel/eve/_.c: a chime when a beacon lights
zox_on_add(beacon_chime_event, [none] beacons.BeaconLitUp, [none] beacons.Beacon);
```

- core's `Dirty` is the general "this changed" event: `zox_on_add(fn, [none] quests.Quest, [none] core.Dirty)`
- an add only fires if the tag wasn't there: an observer can't re-add its own tag; set a target component instead
  and let a system apply it next frame
- keep event state (`Dirty`, `Begin`...) even when nothing reads it yet
- heavy work: the event adds a work tag, a system does the work ([spawning.md](spawning.md))

Real: `TownLeft` in [src/towns/sys/in_town.c](../../src/towns/sys/in_town.c), observed by
[gam/zoxel/eve/_.c](../../gam/zoxel/eve/_.c) (town music). More: [architecture.md](../engine/architecture.md#events-vs-systems).
