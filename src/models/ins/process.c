// model made by graph (a model graph): its run on it (ModelRun) from its first step, its stack's steps run in order
//  (sys/stack.c); Generating while it runs, its voxels and ChunkSize not done (bodies wait). A run on it already
//  starts again
void model_graph_run(ecs* world, entity graph, entity model) {
    if (!zox_valid(model) || !zox_valid(graph)) {
        zox_loge("[model_graph_run] invalid model [%s] or graph [%s]", zox_getn(model), zox_getn(graph));
        return;
    }
    if (!zox_has(graph, GraphStack)) {
        zox_add(graph, GraphStack);     // a loaded graph's (not saved)
    }
    zox_set(model, ModelRun, { .graph = graph });
    if (zox_has(model, ModelRunShapes)) {
        resize_ModelRunShapes(zox_getm(model, ModelRunShapes), 0);
    } else {
        zox_add(model, ModelRunShapes);
    }
    zox_add(model, Generating);
}
