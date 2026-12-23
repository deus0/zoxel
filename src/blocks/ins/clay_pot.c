// its palette's voxels: its Color (the first tint), its dark, for its band
#define clay_pot_clay 1
#define clay_pot_band 2

// a block: a round jar, a u thick and hollow (it's smashed), a belly with a dark band, a neck and an open rim
entity spawn_block_graph_clay_pot(ecs* world, entity realm) {
    const entity graph = spawn_model_graph(world, realm, "block clay pot", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);   // the band
    block_graph_round(world, &last, 1, (byte3) { 2, 0, 2 }, (byte3) { 12, 11, 12 }, 3, clay_pot_clay);
    block_graph_round(world, &last, 1, (byte3) { 2, 5, 2 }, (byte3) { 12, 2, 12 }, 0, clay_pot_band);
    block_graph_round(world, &last, 1, (byte3) { 5, 10, 5 }, (byte3) { 6, 3, 6 }, 0, clay_pot_clay);
    block_graph_round(world, &last, 1, (byte3) { 4, 13, 4 }, (byte3) { 8, 1, 8 }, 0, clay_pot_clay);
    // its inside, up through its neck and rim
    block_graph_round(world, &last, 1, (byte3) { 3, 1, 3 }, (byte3) { 10, 9, 10 }, 3, 0);
    block_graph_round(world, &last, 1, (byte3) { 6, 9, 6 }, (byte3) { 4, 5, 4 }, 0, 0);
    block_graph_surface(world, &last, clay_pot_clay, surface_clay);
    block_graph_surface(world, &last, clay_pot_band, surface_clay);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's clay pot, its colour the realm's clay, its graph the realm's child
entity spawn_zoxel_block_clay_pot(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "clay pot", 0);
    const entity e = spawn_home_block(world, realm, seed, "clay pot", spawn_block_graph_clay_pot(world, realm),
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_clay), seed, 0.5f), zox_id(BlockClayPot), NULL, 0);
    link_hit_sound(world, e, realm, &hit_sound_clay);
    set_smash_block(world, e, realm, (float2) { 3, 5 }, &break_sound_clay);
    return e;
}
