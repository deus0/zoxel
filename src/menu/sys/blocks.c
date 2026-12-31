// the menu realm's blocks, in the order of fun's enum (their places in it), its walker's kind and clothes, its jelly's, and its halls, no chunks yet: a chunk3
//  parent, no terrain, so nothing streams
void menu_blocks_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        const entity tilemap = zox_get_link(world, e, Tilemap);
        if (!zox_valid(tilemap)) {
            continue;       // blocks/sys/spawn.c makes it
        }
        generate_step_end(world, e, zox_id(GenerateMenuBlocks), counter);
        spawn_zoxel_block_dungeon_wall(world, e, seed->value);
        spawn_zoxel_block_dungeon_floor(world, e, seed->value);
        spawn_zoxel_block_dungeon_ceiling(world, e, seed->value);
        spawn_zoxel_block_glow_stone(world, e, seed->value);
        spawn_zoxel_block_torch(world, e, seed->value);     // two: stood, then leant from a side
        spawn_zoxel_block_mossy_dungeon_wall(world, e, seed->value);
        spawn_zoxel_block_vines(world, e, seed->value);
        spawn_zoxel_block_dungeon_debris(world, e, seed->value);
        spawn_zoxel_block_skull(world, e, seed->value);
        spawn_zoxel_block_bones(world, e, seed->value);
        zox_add(e, BlocksDirty);
        const entity walker = spawn_character3_meta(world, prefab_character3_skeleton_npc, e, seed->value, "menu walker", 1);
        zox_add(walker, Villager);      // dressed as one
        spawn_realm_clothes(world, e);
        zox_link(world, e, CharacterLinks, walker);
        spawn_realm_jelly(world, e, prefab_character3_npc, seed->value);
        const entity halls = spawn_chunk3_parent_textured(world, prefab_chunk3_parent, e, e, tilemap, menu_chunk_depth, menu_block_scale);
        zox_link(world, e, TerrainLink, halls);
    }
    zox_sys_on_end();
} zoxd_system(menu_blocks_spawn_system);
