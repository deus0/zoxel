// its palette's voxels: its Color (the first tint), then its swatches in order
#define flowerbox_wood 1
#define flowerbox_soil 2
#define flowerbox_leaf 3
#define flowerbox_petal 4
entity block_graph_flower_box = 0;

// a block: a wooden trough (its Color) on the one under it, soil in it, four flowers: a stem, a head on it
entity spawn_block_graph_flower_box(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block flower box", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "soil", 0);
    block_graph_swatch(world, graph, &last, "stem", 0);
    block_graph_swatch(world, graph, &last, "petal", 0);
    // the trough, its wood the block's color
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 4 }, (byte3) { 16, 6, 8 }, flowerbox_wood);
    block_graph_box(world, &last, 1, (byte3) { 1, 5, 5 }, (byte3) { 14, 1, 6 }, flowerbox_soil);
    // the four flowers: a stem, a head on it
    const byte stems[] = { 2, 6, 10, 13 };
    for (byte i = 0; i < 4; i++) {
        const byte x = stems[i];
        block_graph_box(world, &last, 1, (byte3) { x, 6, 7 }, (byte3) { 1, 4, 1 }, flowerbox_leaf);
        block_graph_box(world, &last, 1, (byte3) { x - 1, 10, 6 }, (byte3) { 3, 2, 3 }, flowerbox_petal);
    }
    block_graph_surface(world, &last, flowerbox_wood, surface_wood);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's flower box, its colour the realm's wood, its soil, stems and petals the realm's
static const block_pick flower_box_picks[] = { { "soil", theme_pick_soil }, { "stem", theme_pick_grass },
    { "petal", theme_pick_petal } };

entity spawn_zoxel_block_flower_box(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 11);
    return spawn_home_block(world, realm, seed, "flower box", block_graph_flower_box,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockFlowerBox),
        block_picks(flower_box_picks));
}
