// a dungeon's wall: heavy courses of basalt, and one moss has crept over (the realm's grass)
static const BlockMotif dungeon_wall_motif =
    { motif_slabs, .size = 100, .gap = 45, .dark = 40, .contrast = 40, .second = 10, .grain = 8, .hard = 1 };

entity spawn_zoxel_block_dungeon_wall(ecs* world, entity realm, lint realm_seed) {
    const entity e = spawn_dungeon_block(world, realm, realm_seed, "dungeon wall", (theme_pick) theme_pick_basalt, 0.8f, dungeon_wall_motif);
    zox_add(e, BlockDungeonBricks);
    return e;
}

entity spawn_zoxel_block_mossy_dungeon_wall(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "mossy dungeon wall", 0);
    const color fill = dungeon_block_color(world, realm, seed_of(realm_seed, "dungeon wall", 0), (theme_pick) theme_pick_basalt, 0.8f);
    const entity model = spawn_model_soil(world, "mossy dungeon wall", realm, seed, fill, 0,
        spawn_block_graph_mossy(world, realm, "block mossy dungeon wall", dungeon_wall_motif));
    zox_setv(model, SecondaryColor, vary_color(realm_color(world, realm, (theme_pick) theme_pick_grass), seed, 0.3f));
    return spawn_dungeon_block_of(world, realm, seed, "mossy dungeon wall", fill, model);
}
