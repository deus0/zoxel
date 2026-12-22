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

static void spawn_zixel_terrain(ecs* world, entity realm) {
    const entity parent = spawn_chunk2_parent(world, realm);
    const lint seed = zox_getv(realm, Seed);
    for (int cy = -1; cy <= 0; cy++) {
        for (int cx = -1; cx <= 0; cx++) {
            byte tiles[chunk2_length * chunk2_length];
            for (int x = 0; x < chunk2_length; x++) {
                const int2 origin = chunk2_local_to_world((int2) { cx, cy }, (int2) { x, 0 });
                const ulong column_seed = seed_of(seed, "tile column", origin.x);
                const int height = (int) (column_seed % 9) - 4;
                for (int y = 0; y < chunk2_length; y++) {
                    const int depth = height - (origin.y + y);
                    tiles[x + y * chunk2_length] = depth < 0 ? 0 :
                        depth == 0 ? (height < -1 ? zixel_sand : zixel_grass) :
                        depth <= 3 ? zixel_dirt : zixel_stone;
                }
            }
            spawn_chunk2(world, parent, (int2) { cx, cy }, tiles);
        }
    }
    mesh_chunk2_parent(world, parent, spawn_tilemap2(world, realm), 0.5f);
}
