// its palette's voxels: its Color (the first tint), then its swatches in order
#define rose_petal 1
#define rose_heart 2
#define rose_stem 3
#define rose_leaf 4

// a rose on its stem: two leaves, petals opening in rings round a darker heart
entity spawn_block_graph_rose(ecs* world, entity realm) {
    const entity graph = spawn_model_graph(world, realm, "block rose", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "heart", 0);
    block_graph_swatch(world, graph, &last, "stem", 0);
    block_graph_swatch(world, graph, &last, "leaf", 0);
    block_graph_box(world, &last, 1, (byte3) { 7, 0, 7 }, (byte3) { 2, 9, 2 }, rose_stem);
    block_graph_box(world, &last, 1, (byte3) { 3, 3, 7 }, (byte3) { 4, 1, 2 }, rose_leaf);
    block_graph_box(world, &last, 1, (byte3) { 2, 4, 6 }, (byte3) { 3, 1, 3 }, rose_leaf);
    block_graph_box(world, &last, 1, (byte3) { 9, 5, 7 }, (byte3) { 4, 1, 2 }, rose_leaf);
    block_graph_box(world, &last, 1, (byte3) { 11, 6, 6 }, (byte3) { 3, 1, 3 }, rose_leaf);
    block_graph_box(world, &last, 1, (byte3) { 6, 8, 6 }, (byte3) { 4, 1, 4 }, rose_leaf);
    // the head: a cup, its outer petals a cross round it, its heart sunk in the top
    block_graph_box(world, &last, 1, (byte3) { 5, 9, 5 }, (byte3) { 6, 5, 6 }, rose_petal);
    block_graph_box(world, &last, 1, (byte3) { 4, 10, 6 }, (byte3) { 8, 3, 4 }, rose_petal);
    block_graph_box(world, &last, 1, (byte3) { 6, 10, 4 }, (byte3) { 4, 3, 8 }, rose_petal);
    block_graph_box(world, &last, 1, (byte3) { 6, 13, 6 }, (byte3) { 4, 1, 4 }, rose_heart);
    block_graph_box(world, &last, 1, (byte3) { 7, 13, 7 }, (byte3) { 2, 2, 2 }, rose_petal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a rose for gardens, all its colours the realm's: its heart its petals' darker; its graph the realm's child
static const block_pick rose_picks[] = { { "stem", theme_pick_plant }, { "leaf", theme_pick_grass } };

entity spawn_zoxel_block_rose(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "rose", 0);
    const color fill = realm_seeded_color(world, realm, (theme_pick) theme_pick_petal, seed, 0, 0.4f);
    const byte max_depth = block_model_depth();
    const entity graph = spawn_block_graph_rose(world, realm);
    const entity model = spawn_model_lods_generated(world, realm, "rose", graph, fill, max_depth, seed);
    set_block_picks(world, realm, model, graph, block_picks(rose_picks));
    model_run_set(world, model, graph, "heart", zox_id(ColorValue), (StackData) { .c = color_mix(fill, color_black, 0.4f) });
    const entity e = spawn_realm_block_model(world, realm, seed, "rose", fill, 0, max_depth, model, model, direction_up);
    zox_setv(e, BlockLightPass, 1);
    link_hit_sound(world, e, realm, &hit_sound_leaves);
    return e;
}
