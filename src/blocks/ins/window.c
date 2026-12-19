// a home's window, its glass see through (spawn_home_block), the realm's; its graph the engine's (block_graph_window)
static const block_pick window_picks[] = { { "glass", theme_pick_glass } };

entity spawn_zoxel_block_window(ecs* world, entity realm, lint realm_seed) {
    return spawn_home_block(world, realm, home_block_seed(realm_seed, 3), "window", block_graph_window,
        home_wood_color(world, realm, realm_seed), zox_id(BlockWindow), block_picks(window_picks));
}
