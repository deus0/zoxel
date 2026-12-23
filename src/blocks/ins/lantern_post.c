// its palette's voxels: its Color (the first tint), then its swatches in order
#define lantern_post 1
#define lantern_metal 2
#define lantern_glow 3
entity block_graph_lantern_post = 0;

// a block: a wooden post (its Color) on the one under it, a glowing glass lantern on it, a metal cap on top
entity spawn_block_graph_lantern_post(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block lantern post", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "metal", 0);
    block_graph_swatch(world, graph, &last, "glow", 255);    // the glass
    // the post, its wood the block's color
    block_graph_box(world, &last, 1, (byte3) { 7, 0, 7 }, (byte3) { 2, 12, 2 }, lantern_post);
    // the lantern: its glass, a metal bar at each of its corners
    block_graph_box(world, &last, 1, (byte3) { 5, 12, 5 }, (byte3) { 6, 3, 6 }, lantern_glow);
    for (byte i = 0; i < 4; i++) {
        block_graph_box(world, &last, 1, (byte3) { i & 1 ? 10 : 5, 12, i & 2 ? 10 : 5 }, (byte3) { 1, 3, 1 }, lantern_metal);
    }
    block_graph_box(world, &last, 1, (byte3) { 5, 15, 5 }, (byte3) { 6, 1, 6 }, lantern_metal);
    block_graph_surface(world, &last, lantern_post, surface_wood);
    block_graph_surface(world, &last, lantern_metal, surface_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's lantern post, its colour the realm's wood, its metal and glow the realm's
static const block_pick lantern_post_picks[] = { { "metal", theme_pick_metal }, { "glow", theme_pick_glow } };

entity spawn_zoxel_block_lantern_post(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 12);
    return spawn_home_block(world, realm, seed, "lantern post", block_graph_lantern_post,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockLanternPost),
        block_picks(lantern_post_picks));
}
