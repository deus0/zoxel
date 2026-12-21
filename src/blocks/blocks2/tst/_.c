static byte block2_test_ready(ecs* world) {
    (void) world;
    return 1;
}

static void block2_metadata_check(ecs* world) {
    const entity realm = zox_new();
    const entity other = zox_new();
    const color fill = { 65, 96, 33, 255 };
    const lint seed = seed_of(72, "fixture tile", 0);
    const entity block = spawn_block2(world, realm, 255, seed, "fixture", fill, zox_id(BlockGrass));
    const entity separate = spawn_block2(world, other, 255, seed, "fixture", fill, 0);
    zox_tst_check(zox_alive(block) && zox_alive(separate), "block spawns failed");
    if (zox_alive(block) && zox_alive(separate)) {
        zox_tst_check(find_block2(world, realm, 255) == block && find_block2(world, other, 255) == separate,
            "indices were not scoped to their realm");
        zox_tst_check(zox_getv(block, Seed) == seed && zox_getv(block, BlockIndex) == 255 &&
            !memcmp(&zox_get(block, Color)->value, &fill, sizeof(fill)) && zox_has(block, BlockGrass),
            "the definition lost its seed, index, color or kind");
        zox_tst_check(zox_getv(block, BlockCollider) == zox_block_solid && zox_getv(block, BlockFriction) == 1,
            "the definition lost shared physical properties");
        zox_tst_check(!zox_has(block, Voxel) && !zox_has(block, BlockModel),
            "the tile definition entered the voxel pipeline");
        const entity texture = zox_get_child_by_id(world, block, zox_id(Texture));
        zox_tst_check(texture && zox_get_link(world, texture, BlockLink) == block &&
            !memcmp(&zox_get(texture, FillColor)->value, &fill, sizeof(fill)), "the definition lacked a linked procedural texture");
        zox_delete(realm);
        zox_tst_check(!zox_alive(block) && !zox_alive(texture) && zox_alive(separate),
            "realm cleanup did not preserve only the other realm's definition");
    } else {
        zox_delete(realm);
    }
    zox_tst_check(!spawn_block2(world, other, 0, seed, "empty", fill, 0) &&
        !find_block2(world, other, 0) && !find_block2(world, other, 1), "empty and missing indices resolved a block");
    zox_tst_check(!spawn_block2(world, other, 255, seed, "duplicate", fill, 0), "a duplicate index was accepted");
    zox_delete(other);
}

static void zox_tsts_blocks2(void) {
    zox_tst_add("block2_metadata", block2_test_ready, block2_metadata_check, 15);
}
