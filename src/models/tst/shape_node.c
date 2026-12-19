// tst: model_shape_node, a create shape node's box filled through its output, its size a graph variable
//  - a graph: colors, a create shape node (its "size" input wired to the graph's "box" variable, 8 a side), a box
//    node whose "shape" input is wired to the shape node's "shape" output, the end
//  - one model at the variable's default: 8 x 8 x 8 solid; another whose run has its own "box" (4 a side,
//    model_run_set): 4 x 4 x 4, the graph's variable unchanged
//  - run: bash bsh/tst.sh model_shape_node
static entity zox_tst_shape_node_graph, zox_tst_shape_node_models[2], zox_tst_shape_node_variable;

static int zox_tst_shape_node_solid(ecs* world, entity model) {
    const byte depth = zox_getv(model, NodeDepth);
    VoxelNode* tree = zox_getm(model, VoxelNode);
    const int length = octree_size(depth);
    int solid = 0;
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        solid += getv_VoxelNode(tree, depth, (byte3) { x, y, z }) != 0;
    }
    return solid;
}

byte zox_tst_model_shape_node_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const entity holder = zox_new();
        const entity colors = spawn_node_model_colors(world, color_white, 1);
        const entity shape = spawn_node_model_shape(world, byte3_zero, byte3_single(2));
        const entity box = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), byte3_zero, byte3_single(1), 1);
        const entity end = spawn_node_model_end(world);
        new_link_single_node(world, colors, shape);
        new_link_single_node(world, shape, box);
        new_link_single_node(world, box, end);
        zox_tst_shape_node_graph = spawn_model_graph(world, holder, "tst_shape_graph", colors);
        zox_tst_shape_node_variable = spawn_node_variable(world, zox_tst_shape_node_graph, "box");
        zox_setv(zox_tst_shape_node_variable, Byte3Value, byte3_single(8));
        wire_node_input(world, shape, zox_id(PinSize), zox_tst_shape_node_variable);
        wire_node_input(world, box, zox_id(PinShape), find_node_pin(world, shape, zox_id(NodeOutput), zox_id(PinShape)));
        for (int i = 0; i < 2; i++) {
            zox_tst_shape_node_models[i] = spawn_vox_lods(world, holder, "tst_shape_model", nodegraph_max_depth, NULL);
            model_graph_run(world, zox_tst_shape_node_graph, zox_tst_shape_node_models[i]);
            if (i) {
                model_run_set(world, zox_tst_shape_node_models[i], zox_tst_shape_node_graph, "box", zox_id(Byte3Value),
                    (StackData) { .b3 = byte3_single(4) });
            }
        }
        step++;
        return 0;
    }
    zox_tst_waiting = "both models generated";
    return !zox_has(zox_tst_shape_node_models[0], Generating) && !zox_has(zox_tst_shape_node_models[1], Generating);
}

void zox_tst_model_shape_node_check(ecs* world) {
    const int solid[2] = { zox_tst_shape_node_solid(world, zox_tst_shape_node_models[0]),
        zox_tst_shape_node_solid(world, zox_tst_shape_node_models[1]) };
    zox_tst_check(solid[0] == 8 * 8 * 8, "the default box filled [%i] voxels, not 512", solid[0]);
    zox_tst_check(solid[1] == 4 * 4 * 4, "the run's own box filled [%i] voxels, not 64", solid[1]);
    zox_tst_check(byte3_equals(zox_getv(zox_tst_shape_node_variable, Byte3Value), byte3_single(8)),
        "the graph's variable changed");
}

// tst: model_run_values, a model's own values (model_run_set) past the old cap of 8: its graph's 10 variables, a
//  create shape node at the 9th ("v8") sized by the 10th ("v9", 8 a side), a box wired to it, the end
//  - the model's own 10 (v9 3 a side): 3 x 3 x 3 filled, 10 variables its own (children), the graph's unchanged
//  - the model deleted: its own variables with it (no leaks)
//  - run: bash bsh/tst.sh model_run_values
#define zox_tst_run_values_count 10
static entity zox_tst_run_values_graph, zox_tst_run_values_model;

byte zox_tst_model_run_values_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const entity holder = zox_new();
        const entity colors = spawn_node_model_colors(world, color_white, 1);
        const entity shape = spawn_node_model_shape(world, byte3_zero, byte3_single(2));
        const entity box = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), byte3_zero, byte3_single(1), 1);
        const entity end = spawn_node_model_end(world);
        new_link_single_node(world, colors, shape);
        new_link_single_node(world, shape, box);
        new_link_single_node(world, box, end);
        zox_tst_run_values_graph = spawn_model_graph(world, holder, "tst_run_values", colors);
        entity variables[zox_tst_run_values_count];
        for (int i = 0; i < zox_tst_run_values_count; i++) {
            char name[8];
            snprintf(name, sizeof(name), "v%i", i);
            variables[i] = spawn_node_variable(world, zox_tst_run_values_graph, name);
            zox_setv(variables[i], Byte3Value, byte3_single(i == 8 ? 0 : 8));
        }
        wire_node_input(world, shape, zox_id(PinPosition), variables[8]);
        wire_node_input(world, shape, zox_id(PinSize), variables[9]);
        wire_node_input(world, box, zox_id(PinShape), find_node_pin(world, shape, zox_id(NodeOutput), zox_id(PinShape)));
        zox_tst_run_values_model = spawn_vox_lods(world, holder, "tst_run_values_model", nodegraph_max_depth, NULL);
        for (int i = 0; i < zox_tst_run_values_count; i++) {
            char name[8];
            snprintf(name, sizeof(name), "v%i", i);
            model_run_set(world, zox_tst_run_values_model, zox_tst_run_values_graph, name, zox_id(Byte3Value),
                (StackData) { .b3 = byte3_single(i == 9 ? 3 : 1) });
        }
        model_graph_run(world, zox_tst_run_values_graph, zox_tst_run_values_model);
        step++;
        return 0;
    }
    zox_tst_waiting = "the model generated";
    return !zox_has(zox_tst_run_values_model, Generating);
}

void zox_tst_model_run_values_check(ecs* world) {
    const entity model = zox_tst_run_values_model;
    const int solid = zox_tst_shape_node_solid(world, model);
    zox_tst_check(solid == 3 * 3 * 3, "the run's own 10th value filled [%i] voxels, not 27", solid);
    entity own[zox_tst_run_values_count + 1];
    const uint count = zox_get_children_by_id(world, model, own, zox_tst_run_values_count + 1, zox_id(NodeVariable));
    zox_tst_check(count == zox_tst_run_values_count, "the model has [%i] own values, not [%i]", count,
        zox_tst_run_values_count);
    const entity graph_v9 = find_node_variable(world, zox_tst_run_values_graph, "v9");
    zox_tst_check(byte3_equals(zox_getv(graph_v9, Byte3Value), byte3_single(8)), "the graph's variable changed");
    zox_delete(model);
    uint left = 0;
    for (uint i = 0; i < count; i++) {
        left += zox_valid(own[i]);
    }
    zox_tst_check(!left, "[%i] of the model's own values outlived it", left);
}

// tst: model_snapshots, a model graph's preview (spawn_model_preview, the editor's graph view): each node's step
//  - colors, a box 8 a side, the end: 3 snapshots, each its node's (SnapshotOfLink)
//  - after colors: no voxels yet; after the box and at the end: 8 x 8 x 8; each with an icon (TextureLink)
//  - the same graph run on a plain model (no StackSnapshots): no snapshots
static entity zox_tst_snapshots_nodes[3], zox_tst_snapshots_preview, zox_tst_snapshots_plain;

byte zox_tst_model_snapshots_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const entity holder = zox_new();
        entity* n = zox_tst_snapshots_nodes;
        n[0] = spawn_node_model_colors(world, color_white, 1);
        n[1] = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), byte3_zero, byte3_single(8), 1);
        n[2] = spawn_node_model_end(world);
        new_link_single_node(world, n[0], n[1]);
        new_link_single_node(world, n[1], n[2]);
        const entity graph = spawn_model_graph(world, holder, "tst_snapshots", n[0]);
        zox_tst_snapshots_preview = spawn_model_preview(world, graph, holder, 666);
        zox_tst_snapshots_plain = spawn_vox_lods(world, holder, "plain", nodegraph_max_depth, NULL);
        model_graph_run(world, graph, zox_tst_snapshots_plain);
        step++;
        return 0;
    }
    zox_tst_waiting = "the preview's 3 snapshots";
    entity snapshots[8];
    return !zox_has(zox_tst_snapshots_preview, Generating) && !zox_has(zox_tst_snapshots_plain, Generating) &&
        zox_get_children_by_id(world, zox_tst_snapshots_preview, snapshots, 8, zox_id(NodeSnapshot)) == 3;
}

void zox_tst_model_snapshots_check(ecs* world) {
    const int expected[3] = { 0, 512, 512 };
    for (int i = 0; i < 3; i++) {
        const entity snapshot = find_node_snapshot(world, zox_tst_snapshots_preview, zox_tst_snapshots_nodes[i]);
        zox_tst_check(snapshot, "node [%i] has no snapshot", i);
        if (!snapshot) {
            continue;
        }
        const int solid = zox_tst_shape_node_solid(world, snapshot);
        zox_tst_check(solid == expected[i], "node [%i]'s step has [%i] voxels, not [%i]", i, solid, expected[i]);
        zox_tst_check(zox_valid(zox_get_link(world, snapshot, TextureLink)), "node [%i]'s snapshot has no icon", i);
    }
    entity none;
    zox_tst_check(!zox_get_children_by_id(world, zox_tst_snapshots_plain, &none, 1, zox_id(NodeSnapshot)),
        "the plain model has snapshots");
}

// tst: model_graph_save, a model graph saved and loaded back makes the same model (its nodes' data saved generically:
//  nodes/fun/save.c): colors, a create shape node's box (its size a graph variable, 6 a side) filled by a box node
//  wired to it, the end; both run: 6 x 6 x 6 each
static entity zox_tst_graph_save_models[2], zox_tst_graph_save_loaded;

byte zox_tst_model_graph_save_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const entity holder = zox_new();
        const entity colors = spawn_node_model_colors(world, color_white, 1);
        const entity shape = spawn_node_model_shape(world, byte3_zero, byte3_single(2));
        const entity box = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), byte3_zero, byte3_single(1), 1);
        const entity end = spawn_node_model_end(world);
        new_link_single_node(world, colors, shape);
        new_link_single_node(world, shape, box);
        new_link_single_node(world, box, end);
        const entity graph = spawn_model_graph(world, holder, "tst_graph_save", colors);
        const entity side = spawn_node_variable(world, graph, "side");
        zox_setv(side, Byte3Value, byte3_single(6));
        wire_node_input(world, shape, zox_id(PinSize), side);
        wire_node_input(world, box, zox_id(PinShape), find_node_pin(world, shape, zox_id(NodeOutput), zox_id(PinShape)));
        const char* path = zox_tst_path("model_graph_save.graph");
        zox_tst_check(save_nodegraph(world, graph, path), "the model graph didn't save");
        zox_tst_graph_save_loaded = load_nodegraph(world, holder, path);
        const entity graphs[2] = { graph, zox_tst_graph_save_loaded };
        for (int i = 0; i < 2; i++) {
            zox_tst_graph_save_models[i] = spawn_vox_lods(world, holder, "tst_graph_save_model", nodegraph_max_depth, NULL);
            model_graph_run(world, graphs[i], zox_tst_graph_save_models[i]);
        }
        step++;
        return 0;
    }
    zox_tst_waiting = "both graphs' models generated";
    return !zox_has(zox_tst_graph_save_models[0], Generating) && !zox_has(zox_tst_graph_save_models[1], Generating);
}

void zox_tst_model_graph_save_check(ecs* world) {
    zox_tst_check(zox_has(zox_tst_graph_save_loaded, ModelGraph), "the loaded graph isn't a model graph");
    for (int i = 0; i < 2; i++) {
        const int solid = zox_tst_shape_node_solid(world, zox_tst_graph_save_models[i]);
        zox_tst_check(solid == 6 * 6 * 6, "the %s graph made [%i] voxels, not 216", i ? "loaded" : "saved", solid);
    }
}
