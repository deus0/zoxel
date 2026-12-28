// a realm's blocks, a file each (blocks/ins), its natural ones in families (families.c); in this order, a new one last: a block's
//  index is its place (saves remap a moved one, chunks3/io/sys/block_table.c)
void blocks_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        generate_step_end(world, e, zox_id(GenerateBlocks), counter);
        if (zox_get(e, BlockLinks)->length) {
            continue;   // generated again: it keeps its blocks, twice as many wouldn't fit a BlockIndex
        }
        // each block's seed its own, from the realm's and its role (seed_of, doc/engine/seeds.md): one added or
        //  moved changes no other's
        const lint s = seed->value;
        spawn_zoxel_block_obsidian(world, e, s);
        spawn_zoxel_block_bricks(world, e, s);
        spawn_zoxel_block_rose(world, e, s);
        spawn_dungeon_blocks(world, e, spawn_zoxel_block_dungeon_wall(world, e, s));
        spawn_zoxel_block_glow_stone(world, e, s);
        spawn_zoxel_block_bed(world, e, s);         // models bigger than a block (doc/plans/multi_block_vox.md)
        spawn_zoxel_block_door(world, e, s);
        spawn_zoxel_block_filler(world, e);
        spawn_zoxel_block_water(world, e, s);
        spawn_zoxel_block_street_lamp(world, e, s);
        spawn_zoxel_block_door_filler(world, e);
        spawn_zoxel_block_oil(world, e, s);
        spawn_zoxel_block_gravity_cube(world, e, s);
        spawn_zoxel_block_chest(world, e, s);
        ore_metal metals[ore_metals_max];
        const byte metals_count = spawn_zoxel_block_ores(world, e, s, metals);
        // a home's (towns/fun/home.c): 1 x 1 x 1, placed facing their placer, light passing them
        spawn_zoxel_block_table(world, e, s);
        spawn_zoxel_block_table_lamp(world, e, s);
        spawn_zoxel_block_stairs(world, e, s);
        spawn_zoxel_block_window(world, e, s);
        spawn_zoxel_block_pot_plant(world, e, s);
        spawn_zoxel_block_bookshelf(world, e, s);
        spawn_zoxel_block_barrel(world, e, s);
        spawn_zoxel_block_crate(world, e, s);
        spawn_zoxel_block_anvil(world, e, s);
        spawn_zoxel_block_hay_bale(world, e, s);
        spawn_zoxel_block_woodpile(world, e, s);
        spawn_zoxel_block_flower_box(world, e, s);
        spawn_zoxel_block_lantern_post(world, e, s);
        spawn_zoxel_block_beehive(world, e, s);
        spawn_zoxel_block_cauldron(world, e, s);
        spawn_zoxel_block_weapon_rack(world, e, s);
        spawn_zoxel_block_families(world, e, s);
        spawn_zoxel_block_sign(world, e, s);
        spawn_zoxel_block_clay_pot(world, e, s);
        spawn_zoxel_block_torch(world, e, s);
        spawn_zoxel_block_dungeon_floor(world, e, s);
        spawn_zoxel_block_dungeon_ceiling(world, e, s);
        spawn_zoxel_block_turrets(world, e, metals, metals_count);
        zox_add(e, BlocksDirty);
        if (dbg_log) {
            zox_log("Realm [%s] Spawning [Blocks]", zox_get_name(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(blocks_realm_spawn_system);

// a realm starts generating (core Generating): its own blocks are work to do
void realm_blocks_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateBlocks));
}
