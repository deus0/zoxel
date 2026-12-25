// a zoxball's halves, a model each: a hollow shell of its kind's colour, lined dark, a glowing band where they meet, and
//  a latch on the base's front (+z) the lid shuts behind
//  - each in its whole ball's cube (EndCubeSize), so both sit on the ball's middle; the lid turns on its back edge
#define zoxball_model_size 30       // the ball's width in its blueprint's 32

entity spawn_model_nodegraph_zoxball(ecs* world, entity parent, color shell, color band, byte lid) {
    const byte3 middle = byte3_single(16);
    const color lining = { 34, 32, 48, 255 }, latch = { 236, 236, 244, 255 };
    const entity root = spawn_node_model_colors(world, shell, 1);
    entity n = node_chain(world, root, spawn_node_model_colors(world, band, 1));
    n = node_chain(world, n, spawn_node_model_colors(world, lining, 1));
    n = node_chain(world, n, spawn_node_model_colors(world, latch, 1));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), middle, byte3_single(zoxball_model_size), 1));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelPaintNode), (byte3) { 0, lid ? 16 : 14, 0 }, (byte3) { 32, 2, 32 }, 2));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), middle, byte3_single(24), 3));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), middle, byte3_single(20), 0));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 0, lid ? 0 : 16, 0 }, (byte3) { 32, 16, 32 }, 0));
    if (!lid) {
        n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 12, 12, 28 }, (byte3) { 8, 8, 4 }, 4));
    }
    const entity end = spawn_node_model_end(world);
    zox_add(end, EndCubeSize);
    node_chain(world, n, end);
    return spawn_model_graph(world, parent, lid ? "zoxball lid" : "zoxball base", root);
}

// the whole ball shut, an item's: solid, its band round its middle, the latch at its front
entity spawn_model_nodegraph_zoxball_whole(ecs* world, entity parent, color shell, color under, color band) {
    const byte3 middle = byte3_single(16);
    const color latch = { 236, 236, 244, 255 };
    const entity root = spawn_node_model_colors(world, under, 1);
    entity n = node_chain(world, root, spawn_node_model_colors(world, shell, 1));
    n = node_chain(world, n, spawn_node_model_colors(world, band, 1));
    n = node_chain(world, n, spawn_node_model_colors(world, latch, 1));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), middle, byte3_single(zoxball_model_size), 1));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelPaintNode), (byte3) { 0, 16, 0 }, (byte3) { 32, 16, 32 }, 2));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelPaintNode), (byte3) { 0, 14, 0 }, (byte3) { 32, 4, 32 }, 3));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { 12, 12, 28 }, (byte3) { 8, 8, 4 }, 4));
    const entity end = spawn_node_model_end(world);
    zox_add(end, EndCubeSize);
    node_chain(world, n, end);
    return spawn_model_graph(world, parent, "zoxball", root);
}

static entity spawn_zoxball_model(ecs* world, entity parent, color shell, color band, byte depth, byte lid) {
    const entity graph = spawn_model_nodegraph_zoxball(world, parent, shell, band, lid);
    return spawn_blueprint_models(world, parent, graph, 1, lid ? "zoxball lid" : "zoxball base", depth, 1).y;
}
