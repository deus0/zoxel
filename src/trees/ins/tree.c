// a tree: a trunk on its roots, branches off its upper half, twigs off those, leaves at their ends
//  - each node's numbers are ranges, its seed picks: how high and leaning, how many branches, how far they reach and
//    whether the crown is round, wide or a cone (the branches' spread and how much shorter the top ones are)
//  - its cube is tree_blocks a side, tree_depth deep: 8 voxels a block, twice as big as a block's own (Block Res 4)
#define tree_blocks 16
#define tree_depth 7
#define tree_shared_depth 6          // the shared ones', a depth less than those up close (vodes3/sys/unique.c)

entity spawn_model_graph_tree(ecs* world) {
    const LimbsLook trunk = {
        .length = { 0.42f, 0.6f }, .radius = 0.033f, .tip = 0.45f, .flare = 0.9f, .spread = { 1, 8 },
        .rise = 0.05f, .wander = 0.09f, .bark = 1, .pieces = 6, .bones = 6 };
    const LimbsLook roots = {
        .count = { 4, 6 }, .length = { 0.18f, 0.25f }, .length_vary = 0.04f, .radius = 0.36f, .tip = 0.35f, .flare = 0.4f,
        .from = { 0.03f, 0.05f }, .spread = { 98, 104 }, .spread_vary = 6, .rise = -0.3f, .wander = 0.2f, .bark = 0.6f, .pieces = 3 };
    const LimbsLook branches = {
        .count = { 6, 10 }, .count_vary = 1, .length = { 0.3f, 0.46f }, .length_vary = 0.05f, .shorter = 0.8f, .radius = 0.6f,
        .tip = 0.45f, .flare = 0.25f, .from = { 0.42f, 0.97f }, .spread = { 42, 74 }, .spread_vary = 9, .rise = 0.16f,
        .wander = 0.16f, .bark = 0.8f, .pieces = 3, .bones = 2 };
    const LimbsLook twigs = {
        .count = { 2, 3 }, .count_vary = 1, .length = { 0.38f, 0.5f }, .length_vary = 0.1f, .shorter = 0.2f, .radius = 0.72f,
        .tip = 0.6f, .from = { 0.4f, 0.92f }, .spread = { 38, 58 }, .spread_vary = 12, .rise = 0.1f, .wander = 0.12f,
        .pieces = 2, .bones = 1 };
    const entity graph = spawn_model_graph(world, 0, "tree", 0);
    entity last = graph;
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1 });
    const entity trunks = block_graph_limbs(world, &last, 0, &trunk);
    block_graph_limbs(world, &last, trunks, &roots);
    const entity forks = block_graph_limbs(world, &last, trunks, &branches);
    const entity ends = block_graph_limbs(world, &last, forks, &twigs);
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1, 1 });
    block_graph_clumps(world, &last, trunks, (float2) { 0.07f, 0.09f }, 0.45f, 0.95f);
    block_graph_clumps(world, &last, forks, (float2) { 0.06f, 0.08f }, 0.45f, 0.92f);
    block_graph_clumps(world, &last, ends, (float2) { 0.045f, 0.065f }, 0.45f, 0.92f);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// the graph of all of them (TreeGraph), grown at import
entity zoxel_tree_graph(ecs* world) {
    entity graph = 0;
    zox_each_begin(TreeGraph);
        graph = e;
    zox_each_end();
    return graph;
}

// a tree's model, of a wood's and leaves' colours, each a little its own by its seed; depth its voxels', tree_depth the finest
//  - its lods sway as grass does, their tops most
entity spawn_zoxel_tree_model(ecs* world, entity parent, color wood, color leaves, byte depth, lint seed) {
    ModelLods lods;
    const entity e = spawn_vox_lods(world, parent, "tree", depth, &lods);
    zox_setv(e, Seed, seed);
    zox_setv(e, Color, vary_color(wood, seed, 0.5f));
    zox_setv(e, SecondaryColor, vary_color(leaves, seed_of(seed, "leaves", 0), 0.8f));
    zox_setv(e, VoxUniqueColors, 10);
    zox_setv(e, VoxColorRange, 0.4f);
    zox_setv(e, BlockScale, tree_blocks * vox_scale_at(depth));
    const float high = tree_blocks * default_vox_scale;
    set_vox_lods_sway(world, &lods, (float2) { -high * 0.5f, high });
    model_graph_run(world, zoxel_tree_graph(world), e);
    return e;
}
