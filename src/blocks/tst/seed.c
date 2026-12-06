// tst: block_seed, a block's generated texture seed comes from its realm seed and index, not the thread's rand state
static byte zox_tst_block_seed_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_block_seed_check(ecs* world) {
    (void) world;
    int wrong = 0;
    for (int i = 0; i < 32; i++) {
        zox_srand(i * 7919u + 1);
        wrong += generate_voxel_seed(666, 3) != generate_voxel_seed(666, 3);
    }
    zox_tst_check(!wrong, "[%i] block seed calls changed with the thread's random state", wrong);
    zox_tst_check(generate_voxel_seed(666, 3) != generate_voxel_seed(667, 3), "different realm seeds made the same block seed");
    const SpawnBlock spawn = { .prefab = prefab_block, .index = 3, .seed = generate_voxel_seed(666, 3), .name = "seeded" };
    const entity block = spawn_block(world, spawn);
    zox_add(block, BlockBaked);
    zox_add(block, SingleTextureBlock);
    const entity realm = zox_new();
    zox_set_parent(world, block, realm);
    zox_tst_check(zox_valid(block) && zox_has(block, Seed) && zox_getv(block, Seed) == spawn.seed,
        "a spawned block lost its generated seed");
    zox_delete(realm);
}

void zox_tsts_blocks() {
    zox_tst_add("block_seed", zox_tst_block_seed_ready, zox_tst_block_seed_check, 30);
    zox_tst_set_setup("block_seed", NULL, 1);
}
