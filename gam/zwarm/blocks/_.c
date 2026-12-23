enum {
    zwarm_water = 1,
    zwarm_sand,
    zwarm_grass,
    zwarm_soil,
    zwarm_stone
};

static void spawn_zwarm_blocks(ecs* world, entity realm, lint seed) {
    spawn_block2(world, realm, zwarm_water, seed_of(seed, "water", 0), "water",
        (color) { 52, 98, 168, 255 }, zox_id(BlockWater));
    spawn_block2(world, realm, zwarm_sand, seed_of(seed, "sand", 0), "sand",
        (color) { 206, 182, 120, 255 }, zox_id(BlockSand));
    spawn_block2(world, realm, zwarm_grass, seed_of(seed, "grass", 0), "grass",
        (color) { 78, 138, 66, 255 }, zox_id(BlockGrass));
    spawn_block2(world, realm, zwarm_soil, seed_of(seed, "soil", 0), "soil",
        (color) { 122, 88, 60, 255 }, zox_id(BlockSoil));
    spawn_block2(world, realm, zwarm_stone, seed_of(seed, "stone", 0), "stone",
        (color) { 108, 108, 120, 255 }, zox_id(BlockStone));
}
