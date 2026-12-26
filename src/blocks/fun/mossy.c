// stone's slabs, then the moss's shades in veins over its faces
entity spawn_block_graph_mossy(ecs* world, entity realm, const char* name, BlockMotif slabs) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelMotifNode));
    slabs.second = slabs.third = 0;     // its other colour is the moss
    zox_setv(first, NodeMotif, slabs);
    const entity moss = block_graph_node(world, &last, zox_id(ModelShadesNode));
    zox_add(moss, ShadeSecondary);
    const entity veins = block_graph_node(world, &last, zox_id(ModelVeinsNode));
    zox_setv(veins, Count, 24);
    block_graph_node(world, &last, zox_id(ModelOutlineNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, realm, name, first);
}
