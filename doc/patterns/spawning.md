# Spawning

Entities are spawned or deleted on the main thread, in the spawn phase: a `zox_system_1` in `zoxp_spawn`. The usual
shape: something marks the work with a tag, the spawn system does it and removes the tag.

The work tag:

```c
// src/beacons/com/_.c
zox_tag(SpawnBeaconLight);    // work: a lit beacon's light to spawn (beacon_light_spawn_system)
// in zox_components_beacons:
    zoxd_tag(SpawnBeaconLight);
```

Marked by an event (or a system) when it's needed:

```c
void beacon_lit_up_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], BeaconLitUp);
        zox_add(it->entities[i], SpawnBeaconLight);
    }
}
```

The spawn system:

```c
// src/beacons/sys/light_spawn.c
// a lit beacon's light, spawned as its child
void beacon_light_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Color);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Color, glow);
        zox_remove(e, SpawnBeaconLight);
        spawn_point_light(world, e, glow->value, zox_getv(e, GlowRange));
    }
    zox_sys_on_end();
} zoxd_system(beacon_light_spawn_system);

// in zox_systems_beacons:
    zox_system_1(beacon_light_spawn_system, zoxp_spawn, [in] colors.Color, [none] beacons.SpawnBeaconLight);
```

- `zox_system_1`: main thread, deferred; only for spawning, deleting and gpu uploads
- remove the work tag as you do it, the query stops matching
- many at once (npcs streaming in): spawn a few a frame and leave the tag on the rest
  (`name_labels_per_frame_max` in [src/stats/sys/world_labels.c](../../src/stats/sys/world_labels.c))
- the cost is mostly after the system, at the merge: [engine/spawning.md](../engine/spawning.md)

Real: `quest_log_filter_event` adds `QuestsDirty`, `quest_log_filter_system` respawns the quest log's icons
([src/quests/ui](../../src/quests/ui)).
