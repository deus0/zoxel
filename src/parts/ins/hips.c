entity spawn_blueprint_hips(
    ecs* world,
    byte3 nsize,
    byte depth,
    color skin_color)
{
    entity e = spawn_node_model_colors(world, skin_color, 1);
    byte3 nposition_1 = byte3_half(nsize);
    entity e2 = spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), nposition_1, nsize, 1);
    zox_set(e2, NodeDepth, { depth });
    new_link_single_node(world, e, e2);
    // Finish Him!
    entity end_node = spawn_node_model_end(world);
    new_link_single_node(world, e2, end_node);
    return spawn_model_graph(world, 0, "hips", e);
}
