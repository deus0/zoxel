// a realm's tile blocks
void zixel_blocks_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        generate_step_end(world, e, zox_id(GenerateBlocks), counter);
        spawn_zixel_blocks(world, e, seed->value);
    }
    zox_sys_on_end();
} zoxd_system(zixel_blocks_spawn_system);

// a realm starts generating (core Generating): its blocks are work to do
static void zixel_blocks_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateBlocks));
}

// a side view: a column's ground, each its own height, sand where it's low
static byte zixel_tile_at(lint seed, int2 tile) {
    const int height = (int) (seed_of(seed, "tile column", tile.x) % 9) - 4;
    const int depth = height - tile.y;
    return depth < 0 ? 0 : depth == 0 ? (height < -1 ? zixel_sand : zixel_grass) : depth <= 3 ? zixel_dirt : zixel_stone;
}

static void spawn_zixel_terrain(ecs* world, entity realm) {
    const entity parent = spawn_chunk2_parent(world, realm);
    spawn_chunks2(world, parent, int2_single(-1), int2_zero, zox_getv(realm, Seed), zixel_tile_at);
    mesh_chunk2_parent(world, parent, spawn_tilemap2(world, realm), 0.5f);
}
