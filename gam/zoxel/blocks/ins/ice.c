// ice, a biome's high water's top, frozen (heights/sys/landfill.c, BlockIce): the realm's coolest light colour, its snow
//  mixed in (pale blue-white), a few close shades in smooth waves, streaked, no grain (glassy), slippery
//  (BlockFriction), harder than snow
entity block_graph_ice = 0;

// shades (VoxColorRange, a few close ones) darkest first, in smooth waves (sand's field), lit from above, streaks of them wandering over its faces
entity spawn_block_graph_ice(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelShadesNode));
    zox_add(first, ShadeSorted);
    block_graph_node(world, &last, zox_id(ModelFieldNode));
    block_graph_node(world, &last, zox_id(ModelSunNode));
    const entity streaks = block_graph_node(world, &last, zox_id(ModelVeinsNode));
    zox_setv(streaks, Count, 6);
    block_graph_node(world, &last, zox_id(ModelOutlineNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block ice", first);
}

entity spawn_zoxel_block_ice(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "ice", 0);
    const color fill = vary_color(color_mix(realm_cool_color(world, realm, zox_id(ColorLight), zox_id(ColorVivid)),
        realm_color(world, realm, (theme_pick) theme_pick_snow), 0.4f), seed, 0.2f);
    const entity model = spawn_model_soil(world, "ice", biome, seed, fill, 0, block_graph_ice);
    zox_setv(model, VoxUniqueColors, 6);
    zox_setv(model, VoxColorRange, 0.1f);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "ice", fill, model, 0);
    zox_add(e, BlockIce);
    zox_setv(e, BlockFriction, 0.15f);
    zox_setv(e, BlockCrumble, 60);
    link_hit_sound(world, e, biome, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 3, 5 }));
    return e;
}
