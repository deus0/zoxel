// tst: model_scatter_node, a scatter node's voxels by their chances, the same seed the same octree
//  - a graph: colors (2), scatter voxel 1 at 50%, scatter voxel 2 at 40% (over the first), the end
//  - three models at depth 4 (4096 voxels): seeds 11, 11 and 12
//  - voxel 2 is 40% of them, voxel 1 30% (50% of the 60% left), air the rest, each within 4%
//  - the two seed 11 models the same voxel by voxel, the seed 12 one not
//  - run: bash bsh/tst.sh model_scatter_node
#define zox_tst_scatter_depth 4
static entity zox_tst_scatter_models[3];

// model's voxels of each value (0, 1, 2), at its depth
static void zox_tst_scatter_counts(ecs* world, entity model, int* counts) {
    const VoxelNode* tree = zox_get(model, VoxelNode);
    const int length = octree_size(zox_tst_scatter_depth);
    counts[0] = counts[1] = counts[2] = 0;
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        const byte value = getv_VoxelNode(tree, zox_tst_scatter_depth, (byte3) { x, y, z });
        if (value < 3) {
            counts[value]++;
        }
    }
}

static int zox_tst_scatter_differences(ecs* world, entity a, entity b) {
    const VoxelNode* ta = zox_get(a, VoxelNode);
    const VoxelNode* tb = zox_get(b, VoxelNode);
    const int length = octree_size(zox_tst_scatter_depth);
    int differences = 0;
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        const byte3 p = (byte3) { x, y, z };
        differences += getv_VoxelNode(ta, zox_tst_scatter_depth, p) != getv_VoxelNode(tb, zox_tst_scatter_depth, p);
    }
    return differences;
}

byte zox_tst_model_scatter_node_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const entity holder = zox_new();
        const entity colors = spawn_node_model_colors(world, color_white, 2);
        const entity first = spawn_node_model_scatter(world, 1, 50);
        const entity second = spawn_node_model_scatter(world, 2, 40);
        const entity end = spawn_node_model_end(world);
        new_link_single_node(world, colors, first);
        new_link_single_node(world, first, second);
        new_link_single_node(world, second, end);
        const entity graph = spawn_model_graph(world, holder, "tst_scatter_graph", colors);
        const lint seeds[3] = { 11, 11, 12 };
        for (int i = 0; i < 3; i++) {
            zox_tst_scatter_models[i] = spawn_vox_lods(world, holder, "tst_scatter_model", zox_tst_scatter_depth, NULL);
            zox_setv(zox_tst_scatter_models[i], Seed, seeds[i]);
            model_graph_run(world, graph, zox_tst_scatter_models[i]);
        }
        step++;
        return 0;
    }
    zox_tst_waiting = "the scattered models";
    for (int i = 0; i < 3; i++) {
        if (zox_has(zox_tst_scatter_models[i], Generating)) {
            return 0;
        }
    }
    return 1;
}

void zox_tst_model_scatter_node_check(ecs* world) {
    const int total = octree_size(zox_tst_scatter_depth) * octree_size(zox_tst_scatter_depth) *
        octree_size(zox_tst_scatter_depth);
    const int shares[3] = { 30, 30, 40 };
    int counts[3];
    zox_tst_scatter_counts(world, zox_tst_scatter_models[0], counts);
    for (int i = 0; i < 3; i++) {
        const int percent = counts[i] * 100 / total;
        zox_tst_check(percent >= shares[i] - 4 && percent <= shares[i] + 4,
            "voxel [%i] is [%i] of [%i] voxels ([%i%%]), not [%i%%]", i, counts[i], total, percent, shares[i]);
    }
    const int same = zox_tst_scatter_differences(world, zox_tst_scatter_models[0], zox_tst_scatter_models[1]);
    const int other = zox_tst_scatter_differences(world, zox_tst_scatter_models[0], zox_tst_scatter_models[2]);
    zox_tst_check(!same, "the same seed scattered [%i] voxels differently", same);
    zox_tst_check(other, "another seed scattered the same voxels");
}
