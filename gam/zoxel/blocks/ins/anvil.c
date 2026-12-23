// its palette's voxels: its Color (the first tint), then its swatches in order
#define anvil_iron 1
#define anvil_face 2
entity block_graph_anvil = 0;

// a block: dark iron, a wide foot, a narrow waist, a long top with a horn stepping out of its end, its face worn bright
entity spawn_block_graph_anvil(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block anvil", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "face", 0);
    block_graph_box(world, &last, 1, (byte3) { 2, 0, 4 }, (byte3) { 12, 3, 8 }, anvil_iron);     // the foot
    block_graph_box(world, &last, 1, (byte3) { 5, 3, 6 }, (byte3) { 6, 5, 4 }, anvil_iron);     // the waist
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 4 }, (byte3) { 16, 4, 8 }, anvil_iron);    // the top
    block_graph_box(world, &last, 1, (byte3) { 13, 10, 12 }, (byte3) { 3, 2, 4 }, anvil_iron);  // the horn
    block_graph_box(world, &last, 1, (byte3) { 1, 11, 5 }, (byte3) { 14, 1, 6 }, anvil_face);   // the face, its rim iron
    block_graph_surface(world, &last, anvil_iron, surface_metal);
    block_graph_surface(world, &last, anvil_face, surface_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's anvil, its colour the realm's metal, its face its steel
static const block_pick anvil_picks[] = { { "face", theme_pick_steel } };

entity spawn_zoxel_block_anvil(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 8);
    return spawn_home_block(world, realm, seed, "anvil", block_graph_anvil,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_metal), seed, 0.3f), zox_id(BlockAnvil),
        block_picks(anvil_picks));
}
