// a dungeon's wall: heavy courses of basalt
entity spawn_zoxel_block_dungeon_wall(ecs* world, entity realm, lint realm_seed) {
    const entity e = spawn_dungeon_block(world, realm, realm_seed, "dungeon wall", (theme_pick) theme_pick_basalt, 0.8f,
        (BlockMotif) { motif_slabs, .size = 100, .gap = 45, .dark = 40, .contrast = 40, .second = 10, .grain = 8, .hard = 1 });
    zox_add(e, BlockDungeonBricks);
    return e;
}
