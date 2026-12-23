// its palette's voxels: its Color (the first tint), then its swatches in order
#define hive_wood 1
#define hive_box 2
#define hive_dark 3
entity block_graph_beehive = 0;

// a block: a wooden stand (its Color), three stacked boxes, dark lines between them, a roof, an entrance slot
entity spawn_block_graph_beehive(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block beehive", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "box", 0);
    block_graph_swatch(world, graph, &last, "entrance", 0);
    // the stand, its wood the block's color
    block_graph_box(world, &last, 1, (byte3) { 3, 0, 3 }, (byte3) { 10, 3, 10 }, hive_wood);
    // the three boxes, a darker line between each pair
    block_graph_box(world, &last, 1, (byte3) { 2, 3, 2 }, (byte3) { 12, 4, 12 }, hive_box);
    block_graph_box(world, &last, 1, (byte3) { 2, 7, 2 }, (byte3) { 12, 4, 12 }, hive_box);
    block_graph_box(world, &last, 1, (byte3) { 2, 11, 2 }, (byte3) { 12, 3, 12 }, hive_box);
    block_graph_box(world, &last, 1, (byte3) { 2, 6, 2 }, (byte3) { 12, 1, 12 }, hive_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 10, 2 }, (byte3) { 12, 1, 12 }, hive_wood);
    // the roof over it all, the entrance slot at its front
    block_graph_box(world, &last, 1, (byte3) { 1, 14, 1 }, (byte3) { 14, 2, 14 }, hive_wood);
    block_graph_box(world, &last, 1, (byte3) { 6, 3, 1 }, (byte3) { 4, 1, 1 }, hive_dark);
    block_graph_surface(world, &last, hive_wood, surface_wood);
    block_graph_surface(world, &last, hive_box, surface_wood);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's beehive, its colour the realm's wood, its boxes pale wax, its entrance dark
static const block_pick beehive_picks[] = { { "box", theme_pick_wax }, { "entrance", theme_pick_shadow } };

entity spawn_zoxel_block_beehive(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 13);
    return spawn_home_block(world, realm, seed, "beehive", block_graph_beehive,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockBeehive),
        block_picks(beehive_picks));
}
