// a tree: a trunk on its roots, branches off its upper half, twigs off those, leaves at their ends
//  - each node's numbers are ranges, its seed picks: how high and leaning, how many branches, how far they reach and
//    whether the crown is round, wide or a cone (the branches' spread and how much shorter the top ones are)
//  - its cube is tree_blocks a side, tree_depth deep: 8 voxels a block, twice as big as a block's own (Block Res 4)
#define tree_blocks 16
#define tree_depth 7

entity spawn_model_graph_tree(ecs* world) {
    const LimbsLook trunk = {
        .length = { 0.42f, 0.6f }, .width = { 0.033f, 0.45f, 0.9f }, .spread = { 1, 8 },
        .curve = { 0.05f, 0.09f, 1 }, .pieces = { 6, 1 } };
    const LimbsLook roots = {
        .count = { 4, 6 }, .length = { 0.18f, 0.25f, 0.04f }, .width = { 0.36f, 0.35f, 0.4f }, .from = { 0.03f, 0.05f },
        .spread = { 98, 104, 6 }, .curve = { -0.3f, 0.2f, 0.6f }, .pieces = { 3, 0 } };
    const LimbsLook branches = {
        .count = { 6, 10, 1 }, .length = { 0.3f, 0.46f, 0.05f }, .width = { 0.6f, 0.45f, 0.25f }, .from = { 0.42f, 0.97f, 0.8f },
        .spread = { 42, 74, 9 }, .curve = { 0.16f, 0.16f, 0.8f }, .pieces = { 3, 1 } };
    const LimbsLook twigs = {
        .count = { 2, 3, 1 }, .length = { 0.38f, 0.5f, 0.1f }, .width = { 0.72f, 0.6f }, .from = { 0.4f, 0.92f, 0.2f },
        .spread = { 38, 58, 12 }, .curve = { 0.1f, 0.12f, 0 }, .pieces = { 2, 0 } };
    const entity graph = spawn_model_graph(world, 0, "tree", 0);
    entity last = graph;
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1 });
    const entity trunks = block_graph_limbs(world, &last, 0, &trunk);
    block_graph_limbs(world, &last, trunks, &roots);
    const entity forks = block_graph_limbs(world, &last, trunks, &branches);
    const entity ends = block_graph_limbs(world, &last, forks, &twigs);
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1, 1 });
    block_graph_clumps(world, &last, trunks, (float3) { 0.07f, 0.09f }, (float3) { 0.45f, 0.95f });
    block_graph_clumps(world, &last, forks, (float3) { 0.06f, 0.08f }, (float3) { 0.45f, 0.92f });
    block_graph_clumps(world, &last, ends, (float3) { 0.045f, 0.065f }, (float3) { 0.45f, 0.92f });
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a tree's model, of a wood and leaves block's colours, each a little its own by its seed
//  - graph: spawn_model_graph_tree's, one for all of them
entity spawn_zoxel_tree_model(ecs* world, entity parent, entity graph, entity wood, entity leaves, lint seed) {
    const entity e = spawn_model_lods_generated(world, parent, "tree", 0, vary_color(zox_getv(wood, Color), seed, 0.5f),
        tree_depth, seed);
    zox_setv(e, SecondaryColor, vary_color(zox_getv(leaves, Color), seed_of(seed, "leaves", 0), 0.8f));
    zox_setv(e, VoxUniqueColors, 10);
    zox_setv(e, VoxColorRange, 0.4f);
    zox_setv(e, BlockScale, tree_blocks * vox_scale_at(tree_depth));
    model_graph_run(world, graph, e);
    return e;
}
