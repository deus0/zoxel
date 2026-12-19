// its palette's voxels: its Color (the first tint), then its swatches in order
#define barrel_wood 1
#define barrel_hoop 2
entity block_graph_barrel = 0;

// a block: staves of wood as a rounded column (wider in the middle), two dark metal hoops, a lid on top
entity spawn_block_graph_barrel(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 70, 70, 75, 255 }, 0);    // a hoop's dark metal
    block_graph_box(world, &last, 1, (byte3) { 2, 0, 2 }, (byte3) { 12, 5, 12 }, barrel_wood);
    block_graph_box(world, &last, 1, (byte3) { 1, 5, 1 }, (byte3) { 14, 5, 14 }, barrel_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 10, 2 }, (byte3) { 12, 4, 12 }, barrel_wood);
    block_graph_box(world, &last, 1, (byte3) { 1, 2, 1 }, (byte3) { 14, 2, 14 }, barrel_hoop);
    block_graph_box(world, &last, 1, (byte3) { 1, 10, 1 }, (byte3) { 14, 2, 14 }, barrel_hoop);
    block_graph_box(world, &last, 1, (byte3) { 1, 14, 1 }, (byte3) { 14, 2, 14 }, barrel_wood);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block barrel", first);
}

// a home's barrel, its colour the realm's wood
entity spawn_zoxel_block_barrel(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 6);
    return spawn_home_block(world, realm, seed, "barrel", block_graph_barrel,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockBarrel));
}
