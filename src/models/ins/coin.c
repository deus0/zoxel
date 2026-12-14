// a coin's model: a thin disc of its metal (two shades), a few stamped spots on its faces; thin along z
entity spawn_model_nodegraph_coin(ecs* world, entity parent, color metal) {
    const byte3 size = get_scaled_size(nodegraph_max_depth, float3_one);
    const byte3 center = byte3_half(size);
    entity n = spawn_node_model_size(world, (float3) { 0.8f, 0.8f, 0.16f }, (float3) { 0.8f, 0.8f, 0.16f });
    zox_add(n, SameXY);
    const entity root = n;
    n = node_chain(world, n, spawn_node_model_colors(world, metal, 2));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), center, size, 1));
    n = node_chain(world, n, spawn_node_model_sprinkle(world, zox_id(ModelSpeckleNode), 2, 6, 4, byte3_zero, size));
    node_chain(world, n, spawn_node_model_end(world));
    return spawn_model_graph(world, parent, "coin", root);
}
