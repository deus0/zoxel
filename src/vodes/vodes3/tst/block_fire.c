// tst: block_fire, a burning block's flames (eve/fire.c), in an air chunk (air_chunk.c, no player)
//  - a torch leant out from a side, turned each way: its flames over its head, turned with it, in its block's colour
//  - its streamer where they are, letting out particles there
//  - a table has none; dug, a torch's flames go with it
//  - run: bash bsh/tst.sh block_fire
static byte zox_tst_bf_stage;
static entity zox_tst_bf_fires[4];

static inline byte3 zox_tst_bf_at(byte i) {
    return (byte3) { 2 + i * 3, 4, 4 };     // the four ways, then a table
}

static inline void zox_tst_bf_set(ecs* world, entity chunk, byte i, byte value) {
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value, .data = value ? 1 + i % 4 : 0,
        .position = zox_tst_bf_at(i) });
}

static inline entity zox_tst_bf_vode(ecs* world, entity chunk, byte i) {
    const VoxelNode* node = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), zox_tst_bf_at(i));
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

// a particle within a block of a place
static inline byte zox_tst_bf_particle(ecs* world, float3 at) {
    byte found = 0;
    zox_each_begin(Particle3D);
        found |= zox_has(e, Position3D) && float3_distance(zox_getv(e, Position3D), at) < zox_getv(zox_tst_world_terrain, BlockScale);
    zox_each_end();
    return found;
}

static byte zox_tst_block_fire_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    zox_tst_progress(zox_tst_bf_stage);
    const entity torch = zox_tst_air_block(world, zox_id(BlockTorchMounted));
    if (zox_tst_bf_stage == 0) {
        const byte table = zox_getv(zox_tst_air_block(world, zox_id(BlockTable)), BlockIndex);
        for (byte i = 0; i < 5; i++) {
            zox_tst_bf_set(world, chunk, i, i < 4 ? zox_getv(torch, BlockIndex) : table);
        }
        zox_tst_bf_stage++;
        return 0;
    }
    if (zox_tst_bf_stage == 1) {
        zox_tst_waiting = "the torches' flames, a particle over each";
        const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
        const float3 fire = zox_getv(torch, BlockFire);
        for (byte i = 0; i < 5; i++) {
            const entity vode = zox_tst_bf_vode(world, chunk, i);
            if (!zox_valid(vode)) {
                return 0;
            }
            const entity flames = zox_get_child_by_id(world, vode, zox_id(VodeFire));
            const entity streamer = zox_valid(flames) ? get_particle3_streamer(world, flames) : 0;
            if (i < 4 && (!zox_valid(streamer) || !zox_tst_bf_particle(world, zox_getv(flames, Position3D)))) {
                return 0;
            }
        }
        for (byte i = 0; i < 4; i++) {
            const entity vode = zox_tst_bf_vode(world, chunk, i);
            const entity flames = zox_get_child_by_id(world, vode, zox_id(VodeFire));
            const float3 at = zox_getv(flames, Position3D);
            const float3 off = float3_scale(float3_sub(at, zox_getv(vode, Position3D)), 1 / scale);
            const float3 right = float4_rotate_float3(block_direction_rotation(i), fire);
            zox_tst_check(float3_distance(off, right) < 0.01f && float3_distance(zox_getv(get_particle3_streamer(world, flames), Position3D), at) < 0.01f,
                "turned [%i], its flames are [%.2f %.2f %.2f] from its middle, not [%.2f %.2f %.2f]", i, off.x, off.y, off.z,
                right.x, right.y, right.z);
            zox_tst_check(color_equals(zox_getv(flames, Color), zox_getv(torch, BlockFireColor)), "its flames aren't its block's colour");
            zox_tst_bf_fires[i] = flames;
            zox_tst_bf_set(world, chunk, i, 0);
        }
        zox_tst_check(!zox_valid(zox_get_child_by_id(world, zox_tst_bf_vode(world, chunk, 4), zox_id(VodeFire))), "a table burns");
        zox_tst_bf_stage++;
        return 0;
    }
    zox_tst_waiting = "the dug torches' flames gone";
    byte left = 0;
    for (byte i = 0; i < 4; i++) {
        left += zox_alive(zox_tst_bf_fires[i]);
    }
    return !left;
}

void zox_tsts_block_fire(ecs* world) {
    zox_tst_add("block_fire", zox_tst_block_fire_ready, NULL, 60);
    zox_tst_set_args("block_fire", "--window 128x128");
    zox_tst_set_setup("block_fire", NULL, 1);
    zox_tst_set_app("block_fire");
}
