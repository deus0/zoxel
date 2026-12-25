// Bodies by distance (doc/design/physics.md Bodies, detail by distance): a body in a chunk nearer than the simulation
//  distance (its chunk's RenderDistance under simulation_distance, physics3/set) is SimulationNear, its parts bodies on
//  their joints (sys/bodies.c); further its parts are its colliders only, posed (terrains collisions)
//  - set as it moves chunks (set_entity_chunk), as its chunk's distance changes (body_simulation_chunk_system), and
//    when the setting does (bodies_simulation_refresh)
//  - its skeleton's bones made bodies, and back, by observers (eve/bodies.c)

static inline void body_simulation_set(ecs* world, entity e, byte distance) {
    if (!zox_has(e, SkeletonOwner)) {
        return;
    }
    const byte is_near = distance < simulation_distance;
    if (is_near == zox_has(e, SimulationNear)) {
        return;
    }
    if (is_near) {
        zox_add(e, SimulationNear);
    } else {
        zox_remove(e, SimulationNear);
    }
}

// its chunk's distance now; on land without chunks (a smooth terrain) all are near
static inline byte body_chunk_distance(ecs* world, entity e) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (zox_valid(terrain) && !zox_has(terrain, ChunkLinks)) {
        return 0;
    }
    const entity chunk = zox_get_link(world, e, ChunkLink);
    return zox_valid(chunk) && zox_has(chunk, RenderDistance) ? zox_getv(chunk, RenderDistance) : 255;
}

// every body again, the setting changed
void bodies_simulation_refresh(ecs* world) {
    zox_each_begin(SkeletonOwner);
    body_simulation_set(world, e, body_chunk_distance(world, e));
    zox_each_end();
}

// a chunk's distance changed (as chunk_entities_lod_system): its bodies near or far
void body_simulation_chunk_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDistance);
    zox_sys_in(ChunkEntities);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDistance, distance);
        zox_sys_i(ChunkEntities, entities);
        for (int j = 0; j < entities->length; j++) {
            if (zox_valid(entities->value[j])) {
                body_simulation_set(world, entities->value[j], distance->value);
            }
        }
        zox_remove(e, SimulateChunkBodies);
    }
    zox_sys_on_end();
} zoxd_system(body_simulation_chunk_system);

// a chunk's distance changed: its characters' bodies are work to do, if it has any
void chunk_bodies_distance_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, Chunk3) && zox_has(e, ChunkEntities) && zox_get(e, ChunkEntities)->length) {
            zox_add(e, SimulateChunkBodies);
        }
    }
}
