// its palette's voxels: its Color (the first tint), then its swatches in order
#define pot_clay 1
#define pot_soil 2
#define pot_leaf 3
#define pot_leaf_dark 4
entity block_graph_pot_plant = 0;

// a block, stood on the one under it: a pot (its Color), its soil, leaves in two greens
entity spawn_block_graph_pot_plant(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block pot plant", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "soil", 0);
    block_graph_swatch(world, graph, &last, "leaf", 0);
    block_graph_swatch(world, graph, &last, "leaf_dark", 0);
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
    return graph;
}

// a home's pot plant, its pot the realm's clay, its soil and leaves the realm's
static const block_pick pot_plant_picks[] = { { "soil", theme_pick_soil }, { "leaf", theme_pick_grass },
    { "leaf_dark", theme_pick_plant } };

entity spawn_zoxel_block_pot_plant(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 4);
    const entity e = spawn_home_block(world, realm, seed, "pot plant", block_graph_pot_plant,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_clay), seed, 0.5f), zox_id(BlockPotPlant),
        block_picks(pot_plant_picks));
    zox_add(e, BlockDecor);
    return e;
}
