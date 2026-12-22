void fetch_neightbor_voxel_nodes(
    ecs* world,
    const ChunkNeighbors* neighbors,
    const VoxelNode** nodes
) {
    for (int i = 0; i < 6; i++) {
        const entity e = neighbors->value[i];
        nodes[i] = zox_valid(e) && zox_has(e, VoxelNode) ? zox_get(e, VoxelNode) : NULL;
    }
}

// a generating chunk's light steps left (sys/generated.c), in its GenerateCounter: the rest are its voxels' steps
static inline byte chunk_light_steps(ecs* world, entity e) {
    return zox_has(e, GenerateChunkLight) + zox_has(e, GenerateChunkSunlit);
}

// a chunk still being made (its save not looked for yet, Initialize, or Generating with steps left before its light): its
//  voxels aren't all in, so no light goes into it, it's lit from its neighbours at its light stage (relight.c). Flooded
//  through its air before its walls were written, light came back out round them: half a home lit inside, loading a game
//  (tst home_light_border)
static inline byte chunk_unmade(ecs* world, entity e) {
    if (!zox_valid(e)) {
        return 0;
    }
    if (zox_has(e, PreInitialize) || zox_has(e, Initialize)) {
        return 1;
    }
    return zox_has(e, Generating) && zox_getv(e, GenerateCounter) > chunk_light_steps(world, e);
}

// neighbours still being made left out (their voxels NULL): a flood stops at them as at a chunk not there
static inline void fetch_neighbors_unmade(ecs* world, const ChunkNeighbors* neighbors, const VoxelNode** nodes) {
    for (int i = 0; i < 6; i++) {
        if (chunk_unmade(world, neighbors->value[i])) {
            nodes[i] = NULL;
        }
    }
}

// a chunk's lights of a channel (zox_light_sky, zox_light_block), NULL without
static inline const LightOctree* chunk_lights(ecs* world, entity e, byte channel) {
    if (!zox_valid(e)) {
        return NULL;
    }
    if (channel == zox_light_block) {
        return zox_has(e, BlockLightOctree) ? zox_get(e, BlockLightOctree) : NULL;
    }
    return zox_has(e, LightOctree) ? zox_get(e, LightOctree) : NULL;
}

void fetch_neightbor_light_nodes(
    ecs* world,
    const ChunkNeighbors* neighbors,
    const LightOctree** nodes,
    byte channel
) {
    for (int i = 0; i < 6; i++) {
        nodes[i] = chunk_lights(world, neighbors->value[i], channel);
    }
}

void fetch_neightbor_propogation_queues(ecs* world,
    const ChunkNeighbors* neighbors,
    LightQueue** queues
) {
    for (int i = 0; i < 6; i++) {
        const entity e = neighbors->value[i];
        if (zox_valid(e)) {
            queues[i] = zox_getm(e, LightQueue);
        } else {
            queues[i] = NULL;
        }
    }
}

void fetch_neighbors_sunlight_queues(
    ecs* world,
    const entity* neighbors,
    SunlightQueue** queues
) {
    for (int i = 0; i < 6; i++) {
        entity e = neighbors[i];
        if (zox_valid(e)) {
            queues[i] = zox_getm(e, SunlightQueue);
        } else {
            queues[i] = NULL;
        }
    }
}

void fetch_neightbor_dark_queues(
    ecs* world,
    const ChunkNeighbors* neighbors,
    DarkQueue** queues
) {
    for (int i = 0; i < 6; i++) {
        entity e = neighbors->value[i];
        if (zox_valid(e)) {
            queues[i] = zox_getm(e, DarkQueue);
        } else {
            queues[i] = NULL;
        }
    }
}

void fetch_neighbors_light_locks(
    ecs* world,
    const entity* neighbors,
    spinlock** locks
) {
    for (int i = 0; i < 6; i++) {
        entity e = neighbors[i];
        locks[i] = zox_valid(e) &&
            zox_has(e, LightLock) ?
                &(zox_getm(e, LightLock)->value) :
                NULL;
    }
}

// each side's chunk's ActiveOctree (a door's open state), NULL where it has none
void fetch_neighbor_actives(ecs* world, const ChunkNeighbors* neighbors, const ActiveOctree** actives) {
    for (int i = 0; i < 6; i++) {
        const entity e = neighbors->value[i];
        actives[i] = zox_valid(e) && zox_has(e, ActiveOctree) ? zox_get(e, ActiveOctree) : NULL;
    }
}

// each neighbour's voxels' lock (meshing and edits hold it while they change or rebuild them), NULL for none
void fetch_neighbors_voxel_locks(ecs* world, const entity* neighbors, spinlock** locks) {
    for (int i = 0; i < 6; i++) {
        const entity e = neighbors[i];
        locks[i] = zox_valid(e) && zox_has(e, VoxelNodeLock) ? &(zox_getm(e, VoxelNodeLock)->value) : NULL;
    }
}
