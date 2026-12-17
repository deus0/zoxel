// A model graph's preview (add_node_preview, for the editor's graph view): the graph run on a model of its own, each
//  node's step copied as it finishes to a NodeSnapshot (its SnapshotOfLink the node), an icon baked of it (TextureLink)
//  - the model is tagged StackSnapshots: its run (sys/stack.c) snapshots each step as it finishes
//  - snapshots are the preview model's children, deleted with it (its holder: the editor's window)
#define model_snapshot_icon 32

void spawn_model_snapshot(ecs* world, entity model, entity node) {
    if (!zox_valid(node) || !zox_valid(model) || !zox_has(model, VoxelNode)) {
        return;
    }
    const byte depth = zox_getv(model, NodeDepth);
    const byte export_only = zox_has(model, ModelRunReport);
    const entity e = zox_new();
    zox_add(e, NodeSnapshot);
    zox_set_ptr(e, VoxelNode, *zox_get(model, VoxelNode));    // copied (its copy hook): the model goes on changing
    zox_set_ptr(e, ColorRGBs, *zox_get(model, ColorRGBs));
    zox_setv(e, NodeDepth, depth);
    zox_setv(e, ChunkSize, export_only ? zox_getv(model, ChunkSize) : int3_single(octree_size(depth)));
    initialize_voxel_lock(world, e);
    zox_link(world, e, SnapshotOfLink, node);
    zox_set_parent_non_fragment(world, e, model);
    if (export_only) return;  // the CLI bakes its own views
    const entity texture = spawn_texture_from_vox(world, e, byte2_single(model_snapshot_icon), direction_front);
    zox_set_parent_non_fragment(world, texture, e);
    zox_link(world, e, TextureLink, texture);
}

// a model graph run on a preview model under holder from seed, each step snapshotted (StackSnapshots); 0 for another
//  graph (add_node_preview)
entity spawn_model_preview(ecs* world, entity graph, entity holder, lint seed) {
    if (!zox_valid(graph) || !zox_has(graph, ModelGraph) || !zox_get_link(world, graph, NodeLink)) {
        return 0;   // not a model graph, or no nodes yet
    }
    const entity model = spawn_vox_lods(world, holder, "preview", nodegraph_max_depth, NULL);
    zox_setv(model, Seed, seed);
    zox_add(model, StackSnapshots);
    model_graph_run(world, graph, model);
    return model;
}
