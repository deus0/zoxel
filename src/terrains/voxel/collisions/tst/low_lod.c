// tst: terrain_low_lod, bodies collide with a coarse chunk whose depth is below its terrain's depth
static zox_tst_clock zox_tst_low_lod_clock;
static entity zox_tst_low_lod_bodies[2];
static byte zox_tst_low_lod_spawned;
static float zox_tst_low_lod_wall_x;

static void zox_tst_low_lod_coarsen(ecs* world, entity terrain) {
    const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, int3_zero);
    zox_tst_check(zox_valid(chunk), "the low LOD terrain has no chunk");
    if (!zox_valid(chunk)) {
        return;
    }
    VoxelNode* node = zox_get_mut(chunk, VoxelNode);
    close_VoxelNode(node);
    create_VoxelNode(node);
    const byte depth = 2;
    const byte length = octree_size(depth);
    const byte step = octree_size(zox_tst_tc_depth - depth);
    zox_setv(chunk, NodeDepth, depth);
    for (byte x = 0; x < length; x++) for (byte y = 0; y < length; y++) for (byte z = 0; z < length; z++) {
        const int3 block = { x * step, y * step, z * step };
        if (zox_tst_tc_is_solid(block)) {
            set_VoxelNode(node, depth, (byte3) { x, y, z }, 1);
        }
    }
    reduce_VoxelNode(node);
    zox_tst_check(getv_VoxelNode(node, depth, (byte3) { 2, 1, 2 }) == 0,
        "a coarse air cell became solid");
    zox_tst_check(getv_VoxelNode(node, depth, (byte3) { 3, 1, 2 }) == 1,
        "the coarse wall cell is empty");
}

static byte zox_tst_low_lod_ready(ecs* world) {
    if (!zox_tst_low_lod_spawned) {
        if (!zox_tst_clock_prepare(&zox_tst_low_lod_clock, 1.0 / 60.0)) {
            return 0;
        }
        zox_tst_low_lod_spawned = 1;
        const int3 chunks[] = { int3_zero };
        const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_tc_is_solid);
        zox_tst_low_lod_coarsen(world, terrain);
        const zox_tst_tc_body bodies[2] = {
            { "coarse drop", { 2, 6, 4 }, { 0, 0, 0 } },
            { "coarse wall", { 2, 2.51f, 4 }, { 80, 0, 0 }, 1 },
        };
        for (byte i = 0; i < 2; i++) {
            zox_tst_low_lod_bodies[i] = zox_tst_tc_spawn_body(world, terrain, &bodies[i]);
        }
        zox_tst_low_lod_wall_x = bodies[1].position.x;
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_low_lod_clock);
    const float wall_x = zox_tst_tc_local(zox_getv(zox_tst_low_lod_bodies[1], Position3D)).x;
    if (wall_x > zox_tst_low_lod_wall_x) {
        zox_tst_low_lod_wall_x = wall_x;
    }
    zox_tst_waiting = "bodies to collide with the coarse chunk";
    return zox_tst_physics_done(zox_tst_low_lod_clock.time, 3.0);
}

static void zox_tst_low_lod_check(ecs* world) {
    (void) world;
    zox_tst_clock_check(&zox_tst_low_lod_clock, "terrain_low_lod");
    const float3 drop = zox_tst_tc_local(zox_getv(zox_tst_low_lod_bodies[0], Position3D));
    zox_tst_check(fabsf(drop.y - zox_tst_tc_rest_y) < 0.01f,
        "the coarse chunk's falling body rests at [%f], expected [%f]", drop.y, zox_tst_tc_rest_y);
    zox_tst_check(zox_getv(zox_tst_low_lod_bodies[0], Grounded) == ground_state_grounded,
        "the coarse chunk's falling body isn't grounded");
    const float face = zox_tst_tc_wall_x - zox_tst_tc_half.x;
    zox_tst_check(zox_tst_low_lod_wall_x <= face + 0.01f && zox_tst_low_lod_wall_x >= face - 0.05f,
        "the coarse wall collision reached [%f], expected its face at [%f]", zox_tst_low_lod_wall_x, face);
    const float wall_x = zox_tst_tc_local(zox_getv(zox_tst_low_lod_bodies[1], Position3D)).x;
    zox_tst_check(wall_x <= face + 0.01f, "the body tunnelled through the coarse wall to [%f]", wall_x);
}

void zox_tsts_terrain_low_lod() {
    zox_tst_add("terrain_low_lod", zox_tst_low_lod_ready, zox_tst_low_lod_check, 30);
}
