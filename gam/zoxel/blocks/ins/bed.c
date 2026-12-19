// the engine's wood furniture's inputs (block_graph_wood_palette: a bed, a door, a table, stairs): a sheet, a pillow,
//  a metal
static const block_pick furniture_picks[] = { { "sheet", theme_pick_linen }, { "pillow", theme_pick_cotton },
    { "metal", theme_pick_metal } };

// a bed: 2 x 1 x 1 blocks (doc/plans/multi_block_vox.md), its graph the engine's (block_graph_bed: vodes/beds sleeps
//  in it), the rest of its box a filler
entity spawn_zoxel_block_bed(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "furniture", 0);
    const color wood = vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.3f);
    const byte max_depth = block_furniture_depth(1);
    const entity model = spawn_model_lods_generated(world, realm, "bed", block_graph_bed, wood, max_depth, seed);
    set_block_picks(world, realm, model, block_graph_bed, block_picks(furniture_picks));
    const entity e = spawn_realm_block_model(world, realm, seed, "bed", wood, 1, max_depth, model, model, direction_front);
    zox_setv(e, BlockSize, ((int3) { 2, 1, 1 }));
    zox_add(e, BlockBed);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    return e;
}

// the filler: the rest of a bed's or door's box, solid, drawn by its base, no item (items/fun/multi_block.c)
entity spawn_zoxel_block_filler(ecs* world, entity realm) {
    SpawnBlock data = {
        .name = "filler",
        .prefab = prefab_block_base,
        .model_type = zox_block_vox,
        .tag = zox_id(BlockFiller),
        .color = color_white,
    };
    const entity e = spawn_block_vox_meta(world, data);
    zox_setv(e, BlockLightPass, 1);   // a bed's: light passes (a door has its own filler)
    zox_set_parent(world, e, realm);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    return e;
}
