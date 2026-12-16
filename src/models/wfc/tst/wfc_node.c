// tst: model_wfc_node, a wfc graph (spawn_model_nodegraph_wfc) run on a model (its run waits for sys/wfc.c)
//  - a source model: an 8 a side box of two coloured stripes, its two colours
//  - the graph's "source" variable references it (ValueLink), wired to the wfc node's "source" input; the node itself
//    holds no model
//  - the model made: done (not Generating), solid voxels, the source's colours
//  - run: bash bsh/tst.sh model_wfc_node
static entity zox_tst_wfc_node_source, zox_tst_wfc_node_model, zox_tst_wfc_node_graph;

byte zox_tst_model_wfc_node_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const entity holder = zox_new();
        const entity source = spawn_vox_lods(world, holder, "tst_wfc_source", nodegraph_max_depth, NULL);
        const byte depth = zox_getv(source, NodeDepth);
        VoxelNode* tree = zox_getm(source, VoxelNode);
        for (byte y = 0; y < 8; y++) {
            voctree_fill_cube(tree, depth, 1 + y % 2, (byte3) { 0, y, 0 }, (byte3) { 8, 1, 8 });
        }
        zox_setv(source, ChunkSize, int3_single(8));
        ColorRGBs* colors = zox_getm(source, ColorRGBs);
        resize_ColorRGBs(colors, 2);
        colors->value[0] = (color_rgb) { 200, 40, 40 };
        colors->value[1] = (color_rgb) { 40, 40, 200 };
        zox_tst_wfc_node_source = source;
        zox_tst_wfc_node_graph = spawn_model_nodegraph_wfc(world, holder, source, wfc_rule_air_border,
            float3_single(1), float3_single(1), float3_zero);
        zox_tst_wfc_node_model = spawn_vox_lods(world, holder, "tst_wfc_model", nodegraph_max_depth, NULL);
        model_graph_run(world, zox_tst_wfc_node_graph, zox_tst_wfc_node_model);
        step++;
        return 0;
    }
    zox_tst_waiting = "the wfc model generated";
    return !zox_has(zox_tst_wfc_node_model, Generating);
}

void zox_tst_model_wfc_node_check(ecs* world) {
    const entity model = zox_tst_wfc_node_model;
    const byte depth = zox_getv(model, NodeDepth);
    VoxelNode* tree = zox_getm(model, VoxelNode);
    const int length = octree_size(depth);
    int solid = 0;
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        solid += getv_VoxelNode(tree, depth, (byte3) { x, y, z }) != 0;
    }
    const ColorRGBs* colors = zox_get(model, ColorRGBs);
    const entity variable = find_named_child(world, zox_tst_wfc_node_graph, zox_id(NodeVariable), "source");
    zox_log("[tst] [metric] model_wfc_node: [%i] solid voxels, [%i] colours", solid, colors->length);
    zox_tst_check(variable && zox_get_link(world, variable, ValueLink) == zox_tst_wfc_node_source,
        "the graph has no \"source\" variable referencing the source model");
    zox_tst_check(solid > 0, "the wfc node made no voxels");
    zox_tst_check(colors->length == 2 && color_rgb_equals(colors->value[0], (color_rgb) { 200, 40, 40 }),
        "the model has [%i] colours, not the source's 2", colors->length);
}
