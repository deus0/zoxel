// its palette's voxels: its Color (the first tint), then its swatches in order
#define hay_straw 1
#define hay_twine 2
entity block_graph_hay_bale = 0;

// a block: a straw bale, two darker twine bands wrapped round it
entity spawn_block_graph_hay_bale(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 120, 85, 40, 255 }, 0);    // the twine's dark brown
    block_graph_box(world, &last, 1, byte3_zero, (byte3) { 16, 14, 16 }, hay_straw);
    block_graph_box(world, &last, 1, (byte3) { 4, 0, 0 }, (byte3) { 1, 14, 16 }, hay_twine);
    block_graph_box(world, &last, 1, (byte3) { 11, 0, 0 }, (byte3) { 1, 14, 16 }, hay_twine);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block hay bale", first);
}

// a home's hay bale, its colour the realm's sand
entity spawn_zoxel_block_hay_bale(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 9);
    return spawn_home_block(world, realm, seed, "hay bale", block_graph_hay_bale,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_sand), seed, 0.3f), zox_id(BlockHayBale));
}
