// its palette's voxels: its Color (the first tint), its dark
#define crate_wood 1
#define crate_plank 2
entity block_graph_crate = 0;

// a block: a wooden box, hollow, a u thick (it's smashed), darker planks along its 12 edges, flush diagonal braces on each face
entity spawn_block_graph_crate(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block crate", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);   // the planks
    for (byte side = 0; side < 2; side++) {
        const byte at = side * 15;
        block_graph_box(world, &last, 1, (byte3) { at, 0, 0 }, (byte3) { 1, 16, 16 }, crate_wood);
        block_graph_box(world, &last, 1, (byte3) { 0, at, 0 }, (byte3) { 16, 1, 16 }, crate_wood);
        block_graph_box(world, &last, 1, (byte3) { 0, 0, at }, (byte3) { 16, 16, 1 }, crate_wood);
    }
    // planks along the cube's 12 edges, 2 voxels thick
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 16, 2, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 0 }, (byte3) { 16, 2, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 14 }, (byte3) { 16, 2, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 14 }, (byte3) { 16, 2, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 2, 16, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 14, 0, 0 }, (byte3) { 2, 16, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 14 }, (byte3) { 2, 16, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 14, 0, 14 }, (byte3) { 2, 16, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 2, 2, 16 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 14, 0, 0 }, (byte3) { 2, 2, 16 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 0 }, (byte3) { 2, 2, 16 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 14, 14, 0 }, (byte3) { 2, 2, 16 }, crate_plank);
    // a stepped diagonal brace on each face, flush with it
    for (byte i = 0; i < 4; i++) {
        const byte a = 2 + 3 * i;
        block_graph_box(world, &last, 1, (byte3) { a, a, 0 }, (byte3) { 3, 3, 1 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { a, a, 15 }, (byte3) { 3, 3, 1 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { 0, a, a }, (byte3) { 1, 3, 3 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { 15, a, a }, (byte3) { 1, 3, 3 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { a, 0, a }, (byte3) { 3, 1, 3 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { a, 15, a }, (byte3) { 3, 1, 3 }, crate_plank);
    }
    block_graph_surface(world, &last, crate_wood, surface_wood);
    block_graph_surface(world, &last, crate_plank, surface_wood);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's crate, its colour the realm's wood
entity spawn_zoxel_block_crate(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 7);
    const entity e = spawn_home_block(world, realm, seed, "crate", block_graph_crate,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockCrate), NULL, 0);
    set_smash_block(world, e, realm, (float2) { 6, 9 }, &break_sound_wood);
    return e;
}
