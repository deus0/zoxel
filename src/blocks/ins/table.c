// a home's first blocks (towns/fun/home.c) share its wood: the home seed's
static inline color home_wood_color(ecs* world, entity realm, lint realm_seed) {
    return vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), home_block_seed(realm_seed, 0), 0.3f);
}

// a home's bedside table, its graph the engine's (block_graph_table)
entity spawn_zoxel_block_table(ecs* world, entity realm, lint realm_seed) {
    const entity e = spawn_home_block(world, realm, home_block_seed(realm_seed, 0), "table", block_graph_table,
        home_wood_color(world, realm, realm_seed), zox_id(BlockTable), block_picks(furniture_picks));
    zox_add(e, BlockDecor);
    return e;
}
