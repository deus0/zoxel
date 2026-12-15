// a potion's model: a glass jar (voxel 1, see through: potion_materials), a liquid inside it (2), a cork in its neck
//  (3), in the graph's space (32 a side, unscaled: no size node)
//  - its liquid's box a graph variable, "liquid": a model's run sets its own (potion_model_run), its level, one graph
//    for every level; from the jar's floor (a box is at least a voxel tall), the floor drawn again over it
#define potion_liquid_height 16
static const byte potion_materials[] = { zox_block_material_liquid, zox_block_material_solid, zox_block_material_solid };

// the liquid's box at a level, 0 empty to 1 full (and the floor under it)
static inline byte3 potion_liquid_size(float level) {
    return (byte3) { 12, 1 + (byte) lroundf(clampf(level, 0, 1) * potion_liquid_height), 12 };
}

// its liquid (last set to its last node): a box node on a create shape node's box, its size the graph's "liquid"; their
//  pins made wired (in a system a graph's new pins aren't found to wire, wire_node_input, till the merge)
static inline entity spawn_node_model_potion_liquid(ecs* world, entity graph, entity* last) {
    const entity level = spawn_node_variable(world, graph, "liquid");
    zox_setv(level, Byte3Value, potion_liquid_size(1));
    const entity shape = spawn_node_model(world, prefab_node_model, zox_id(ModelShapeNode));
    const entity at = spawn_node_input(world, shape, zox_id(PinPosition), 0, 0);
    zox_setv(at, Byte3Value, ((byte3) { 10, 0, 10 }));
    spawn_node_input(world, shape, zox_id(PinSize), level, 0);
    const entity box = spawn_node_model(world, prefab_node_model, zox_id(ModelBoxNode));
    zox_setv(box, NodeVoxel, 2);
    spawn_node_input(world, box, zox_id(PinShape), spawn_node_output(world, shape, zox_id(PinShape)), 0);
    *last = node_chain(world, shape, box);
    return shape;
}

entity spawn_model_nodegraph_potion(ecs* world, entity parent, color glass, color liquid, color cork) {
    const entity root = spawn_node_model_colors(world, glass, 1);
    const entity graph = spawn_model_graph(world, parent, "potion", root);
    entity last;
    entity n = node_chain(world, root, spawn_node_model_colors(world, liquid, 1));
    n = node_chain(world, n, spawn_node_model_colors(world, cork, 1));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 9, 0, 9 }, (byte3) { 14, 19, 14 }, 1));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 12, 19, 12 }, (byte3) { 8, 5, 8 }, 1));
    // Leave a glass shoulder at y=18 to join the body to the neck around its opening.
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 10, 1, 10 }, (byte3) { 12, 17, 12 }, 0));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 13, 18, 13 }, (byte3) { 6, 6, 6 }, 0));
    const entity liquid_first = spawn_node_model_potion_liquid(world, graph, &last);
    node_chain(world, n, liquid_first);
    n = last;
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 10, 0, 10 }, (byte3) { 12, 1, 12 }, 1));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 13, 21, 13 }, (byte3) { 6, 5, 6 }, 3));
    node_chain(world, n, spawn_node_model_end(world));
    return graph;
}

// runs a potion graph on a model at a level (its run's own "liquid"), again on one it made (its colours made again)
void potion_model_run(ecs* world, entity graph, entity model, float level) {
    if (zox_has(model, ColorRGBs)) {
        resize_ColorRGBs(zox_getm(model, ColorRGBs), 0);
    }
    ModelRun run = { .graph = graph };
    model_run_set(&run, "liquid", (StackData) { .b3 = potion_liquid_size(level) });
    model_graph_run(world, graph, model);
    zox_set_ptr(model, ModelRun, run);
}
