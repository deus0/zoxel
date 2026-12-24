// a character in a voxel terrain (LinkChunk) now, what its ray casts into
void raycaster_spawn_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        if (!zox_valid(zox_get_link(world, e, RaycasterLink))) {
            spawn_raycaster(world, e);
        }
    }
}

void zox_events_vrays(ecs* world) {
    zox_on_add(raycaster_spawn_event, [none] (core.TerrainLink, *), [none] characters.Character, [none] chunks3.LinkChunk);
}
