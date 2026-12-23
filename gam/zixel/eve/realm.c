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

#define zixel_tile_scale 0.5f
#define zixel_chunks (int2) { 4, 2 }    // each way from the middle
#define zixel_hill_frequency 0.03
#define zixel_hill_height 36            // from the lowest valley to the highest hill, tiles
#define zixel_sand_height -4            // ground this low is sand

// a side view: the ground's top tile in a column, hills rolling
static int zixel_height_at(lint seed, int x) {
    const double from = 4096;       // the noise's own middle, past its mirror at 0
    const double height = perlin_octaves(from + x, from, zixel_hill_frequency, (uint) seed_of(seed, "hills", 0), 3);
    return (int) floor((height - 0.45) * zixel_hill_height);
}

static byte zixel_tile_at(lint seed, int2 tile) {
    const int height = zixel_height_at(seed, tile.x);
    const int depth = height - tile.y;
    const byte sandy = height <= zixel_sand_height;
    return depth < 0 ? 0 : depth == 0 ? (sandy ? zixel_sand : zixel_grass) : depth <= 3 ? (sandy ? zixel_sand : zixel_dirt) : zixel_stone;
}

static void spawn_zixel_terrain(ecs* world, entity realm) {
    const entity parent = spawn_chunk2_parent(world, realm);
    const int2 chunks = zixel_chunks;
    spawn_chunks2(world, parent, int2_multiply1(chunks, -1), int2_sub(chunks, int2_single(1)), zox_getv(realm, Seed), zixel_tile_at);
    mesh_chunk2_parent(world, parent, spawn_tilemap2(world, realm), zixel_tile_scale);
}
