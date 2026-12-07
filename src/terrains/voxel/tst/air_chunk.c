// A fixture: an all air chunk at full detail, in a world of its own (no player or streaming)
//  - for tests that build something in an empty chunk (place_mesh, water_block, water_flow, water_splash)
//  - register the test with zox_tst_set_setup(name, NULL, 1): it runs on the menus, no game started
//  - its realm: zox_tst_world_realm, its terrain: zox_tst_world_terrain
//  - block voxes spawn in it (vodes3/sys/spawn.c): place a block and wait for its voxel's link
entity zox_tst_air_found = 0;

// the chunk once its initial neighbor lookup has run
entity zox_tst_air_chunk(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    zox_tst_waiting = "the all air chunk to initialize";
    if (!zox_tst_air_found) {
        zox_tst_air_found = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, terrain,
            (int3) { 0, render_distance_y, 0 }, zox_getv(terrain, NodeDepth));
        zox_setv(zox_tst_air_found, ChunkEntities, 0);
        zox_add(zox_tst_air_found, SunnyChunk);
        return 0;
    }
    return zox_has(zox_tst_air_found, PreInitialize) || zox_has(zox_tst_air_found, FindNeighbors) ? 0 : zox_tst_air_found;
}

// a realm block by its tag, i.e. zox_tst_air_block(world, zox_id(BlockWater))
static inline entity zox_tst_air_block(ecs* world, entity tag) {
    return zox_get_child_by_id(world, zox_tst_world_realm, tag);
}

// a block position local to the chunk, to a world position at its middle
static inline float3 zox_tst_air_position(ecs* world, entity chunk, float3 local) {
    const entity terrain = zox_tst_world_terrain;
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const float scale = zox_getv(terrain, BlockScale);
    const int3 c = zox_getv(chunk, ChunkPosition);
    return (float3) { (c.x * length + local.x + 0.5f) * scale, (c.y * length + local.y + 0.5f) * scale, (c.z * length + local.z + 0.5f) * scale };
}
