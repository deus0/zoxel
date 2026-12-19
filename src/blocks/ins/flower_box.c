// its palette's voxels: its Color (the first tint), then its swatches in order
#define flowerbox_wood 1
#define flowerbox_soil 2
#define flowerbox_leaf 3
#define flowerbox_petal 4
entity block_graph_flower_box = 0;

// a block: a wooden trough (its Color) on the one under it, soil in it, four flowers: a stem, a head on it
entity spawn_block_graph_flower_box(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 92, 64, 40, 255 }, 0);    // the soil's dark brown
    block_graph_swatch(world, &last, (color) { 86, 160, 64, 255 }, 0);   // the stems' green
    block_graph_swatch(world, &last, (color) { 215, 115, 160, 255 }, 0); // the petals' pink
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
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block flower box", first);
}

// a home's flower box, its colour the realm's wood
entity spawn_zoxel_block_flower_box(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 11);
    return spawn_home_block(world, realm, seed, "flower box", block_graph_flower_box,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockFlowerBox));
}
