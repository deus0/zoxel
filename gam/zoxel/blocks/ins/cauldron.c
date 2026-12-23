// its palette's voxels: its Color (the first tint), then its swatches in order
#define cauldron_iron 1
#define cauldron_brew 2
entity block_graph_cauldron = 0;

// a block: three short legs (its Color), the pot's two stacked boxes, a rim, a glowing brew on top
entity spawn_block_graph_cauldron(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block cauldron", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "brew", 255);    // glowing
    // the three legs, its iron the block's color
    block_graph_box(world, &last, 1, (byte3) { 3, 0, 3 }, (byte3) { 2, 2, 2 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 11, 0, 3 }, (byte3) { 2, 2, 2 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 7, 0, 11 }, (byte3) { 2, 2, 2 }, cauldron_iron);
    // the pot's body, its rim, the brew's surface over it
    block_graph_box(world, &last, 1, (byte3) { 2, 2, 2 }, (byte3) { 12, 8, 12 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 1, 4, 1 }, (byte3) { 14, 4, 14 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 2, 10, 2 }, (byte3) { 12, 1, 12 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 3, 10, 3 }, (byte3) { 10, 1, 10 }, cauldron_brew);   // in the rim, after it: the rim a ring
    block_graph_surface(world, &last, cauldron_iron, surface_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's cauldron, its colour the realm's metal, its brew its magic
static const block_pick cauldron_picks[] = { { "brew", theme_pick_magic } };

entity spawn_zoxel_block_cauldron(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 14);
    return spawn_home_block(world, realm, seed, "cauldron", block_graph_cauldron,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_metal), seed, 0.3f), zox_id(BlockCauldron),
        block_picks(cauldron_picks));
}
