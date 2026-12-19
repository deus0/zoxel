// its palette's voxels: its Color (the first tint), then its swatches in order
#define pot_clay 1
#define pot_soil 2
#define pot_leaf 3
#define pot_leaf_dark 4
entity block_graph_pot_plant = 0;

// a block, stood on the one under it: a pot (its Color), its soil, leaves in two greens
entity spawn_block_graph_pot_plant(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 92, 64, 40, 255 }, 0);
    block_graph_swatch(world, &last, (color) { 86, 160, 64, 255 }, 0);
    block_graph_swatch(world, &last, (color) { 44, 104, 40, 255 }, 0);
    block_graph_box(world, &last, 1, (byte3) { 5, 0, 5 }, (byte3) { 6, 1, 6 }, pot_clay);
    block_graph_box(world, &last, 1, (byte3) { 4, 1, 4 }, (byte3) { 8, 5, 8 }, pot_clay);
    block_graph_box(world, &last, 1, (byte3) { 3, 6, 3 }, (byte3) { 10, 1, 10 }, pot_clay);
    block_graph_box(world, &last, 1, (byte3) { 4, 6, 4 }, (byte3) { 8, 1, 8 }, pot_soil);
    block_graph_box(world, &last, 1, (byte3) { 7, 7, 7 }, (byte3) { 2, 3, 2 }, pot_leaf_dark);
    block_graph_box(world, &last, 1, (byte3) { 4, 10, 4 }, (byte3) { 8, 3, 8 }, pot_leaf);
    block_graph_box(world, &last, 1, (byte3) { 5, 13, 5 }, (byte3) { 6, 2, 6 }, pot_leaf_dark);
    block_graph_box(world, &last, 1, (byte3) { 2, 9, 6 }, (byte3) { 3, 2, 4 }, pot_leaf);
    block_graph_box(world, &last, 1, (byte3) { 11, 9, 6 }, (byte3) { 3, 2, 4 }, pot_leaf);
    block_graph_box(world, &last, 1, (byte3) { 6, 9, 2 }, (byte3) { 4, 2, 3 }, pot_leaf_dark);
    block_graph_box(world, &last, 1, (byte3) { 6, 9, 11 }, (byte3) { 4, 2, 3 }, pot_leaf_dark);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block pot plant", first);
}

// a home's pot plant, its colour the realm's wood
entity spawn_zoxel_block_pot_plant(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 4);
    return spawn_home_block(world, realm, seed, "pot plant", block_graph_pot_plant,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockPotPlant));
}
