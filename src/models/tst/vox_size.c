// manual test: vox_size, a model's as big in the world at every depth it's made at (vox_scale_at: a finer one's voxels smaller)
//  - a box over 3/4 of its cube at depths 1 to 7: its bounds (get_model_bounds, a character's collider) as at 7, but for a voxel
//  - filled from its bounds' bottom to their top, no gap under it (it floats)
//  - run: bash bsh/tst.sh vox_size
#define zox_tst_vs_depths 7
static entity zox_tst_vs_models[zox_tst_vs_depths];

static byte zox_tst_vox_size_ready(ecs* world) {
    if (!zox_tst_vs_models[0]) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        zox_defer_begin();     // made in a system, as a realm's are
        const entity holder = zox_new();
        const byte3 cube = get_scaled_size(nodegraph_max_depth, float3_one);
        const entity root = spawn_node_model_size(world, float3_single(0.75f), float3_single(0.75f));
        const entity fill = spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), byte3_half(cube), cube, 1);
        const entity colors = spawn_node_model_colors(world, color_white, 1);
        new_link_single_node(world, root, colors);
        new_link_single_node(world, colors, fill);
        new_link_single_node(world, fill, spawn_node_model_end(world));
        const entity graph = spawn_model_graph(world, holder, "tst_box", root);
        for (int i = 0; i < zox_tst_vs_depths; i++) {
            zox_tst_vs_models[i] = spawn_blueprint_models_materials(world, holder, graph, 1, "tst_box", 1 + i, 1, NULL, vox_scale_at(1 + i)).y;
        }
        zox_defer_end();
        return 0;
    }
    zox_tst_waiting = "the boxes generated";
    for (int i = 0; i < zox_tst_vs_depths; i++) {
        if (zox_has(zox_tst_vs_models[i], Generating)) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_vox_size_check(ecs* world) {
    float finest_scale = 0, scale = 0;
    float3 finest = float3_zero, bounds = float3_zero;
    get_model_bounds(world, zox_tst_vs_models[zox_tst_vs_depths - 1], &finest_scale, &finest);
    for (int i = 0; i < zox_tst_vs_depths; i++) {
        const entity model = zox_tst_vs_models[i];
        const byte depth = zox_getv(model, NodeDepth);
        const VoxelNode* tree = zox_get(model, VoxelNode);
        const int3 size = zox_getv(model, ChunkSize);
        const int length = octree_size(depth);
        int low = length, high = -1;
        for (int y = 0; y < length; y++) {
            if (getv_VoxelNode(tree, depth, (byte3) { size.x / 2, y, size.z / 2 })) {
                low = int_min(low, y);
                high = y;
            }
        }
        get_model_bounds(world, model, &scale, &bounds);
        zox_log("[tst] [metric] vox_size: depth [%i] bounds [%.4f] of [%i] voxels, filled [%i] to [%i]", depth, bounds.y, size.y, low, high);
        zox_tst_check(depth == 1 + i, "made at depth [%i], not [%i]", depth, 1 + i);
        zox_tst_check(bounds.y > 0 && fabsf(bounds.y - finest.y) <= scale, "depth [%i]: bounds [%.4f], [%.4f] at the finest", depth, bounds.y, finest.y);
        zox_tst_check(low == 0 && high == size.y - 1, "depth [%i]: filled [%i] to [%i] of [%i]", depth, low, high, size.y);
    }
}
