// stone's slabs, then the moss's shades in veins over its faces
entity spawn_block_graph_mossy(ecs* world, entity realm, const char* name, BlockMotif slabs) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelMotifNode));
    slabs.second = slabs.third = 0;     // its other colour is the moss
    zox_setv(first, NodeMotif, slabs);
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 0, 1 });    // of its second colour
    block_graph_node_set(world, &last, zox_id(ModelVeinsNode), (byte3) { 24 });
    block_graph_node(world, &last, zox_id(ModelOutlineNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, realm, name, first);
}
