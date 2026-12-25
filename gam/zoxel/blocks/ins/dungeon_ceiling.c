// a dungeon's ceiling: rough rock, jagged facets overhead
entity spawn_zoxel_block_dungeon_ceiling(ecs* world, entity realm, lint realm_seed) {
    const entity e = spawn_dungeon_block(world, realm, realm_seed, "dungeon ceiling", (theme_pick) theme_pick_shadow, 1.0f,
        (BlockMotif) { motif_crystals, .size = 80, .gap = 40, .dark = 35, .contrast = 50, .second = 8, .grain = 4, .hard = 1 });
    zox_add(e, BlockDungeonCeiling);
    return e;
}
