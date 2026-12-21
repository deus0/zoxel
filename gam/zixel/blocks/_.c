enum {
    zixel_grass = 1,
    zixel_dirt,
    zixel_stone,
    zixel_sand
};

static void spawn_zixel_blocks(ecs* world, entity realm, lint seed) {
    spawn_block2(world, realm, zixel_grass, seed_of(seed, "grass", 0), "grass",
        (color) { 72, 143, 53, 255 }, zox_id(BlockGrass));
    spawn_block2(world, realm, zixel_dirt, seed_of(seed, "dirt", 0), "dirt",
        (color) { 125, 83, 53, 255 }, zox_id(BlockSoil));
    spawn_block2(world, realm, zixel_stone, seed_of(seed, "stone", 0), "stone",
        (color) { 115, 116, 125, 255 }, zox_id(BlockStone));
    spawn_block2(world, realm, zixel_sand, seed_of(seed, "sand", 0), "sand",
        (color) { 218, 190, 113, 255 }, zox_id(BlockSand));
}
