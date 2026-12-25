// the room helpers, glow_relight's (the game, gam/zoxel/world/tst/terrains) and the doors' tests
static inline void zox_tst_room_set(ecs* world, entity chunk, byte3 position, byte value, byte data) {
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value, .data = data, .position = position });
}

// its lights settled: nothing queued in it or its sides, its edits done, for 10 frames in a row
static inline byte zox_tst_room_settled(ecs* world, entity chunk, int* frames) {
    byte busy = zox_chunk_lighting_busy(world, chunk) || zox_get(chunk, VoxelNodeQueue)->count;
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (byte d = 0; d < 6 && !busy; d++) {
        busy = zox_valid(neighbors->value[d]) && zox_has(neighbors->value[d], LightQueue) &&
            zox_chunk_lighting_busy(world, neighbors->value[d]);
    }
    *frames = busy ? 0 : *frames + 1;
    return *frames >= 10;
}

static inline byte zox_tst_room_light(ecs* world, entity chunk, byte3 position) {
    return chunk_light_brightest(world, chunk, zox_getv(chunk, NodeDepth), position);
}
