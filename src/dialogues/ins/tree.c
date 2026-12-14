
entity2 spawn_dialogue_tree_texts(
    ecs* world,
    entity parent,
    char** texts,
    byte count)
{
    if (!count) {
        zox_loge("[spawn_dialogue_tree_texts] Invalid [texts]");
        return (entity2) { };
    }
    entity first_node = 0;
    entity last_node = 0;
    for (int i = 0; i < count; i++) {
        entity e2 = spawn_node_speech(world, texts[i]);
        if (!first_node) {
            // if first node
            first_node = e2;
        } else {
            new_link_single_node(world, last_node, e2);
        }
        last_node = e2;
    }
    // a graph (nodes/fun/graph.c) its speech starts: the editor opens it, tagged Dialogue for its npcs to link
    const entity graph = spawn_nodegraph(world, 0, "dialogue");
    new_link_single_node(world, graph, first_node);
    zox_add(graph, Dialogue);
    if (parent) {
        zox_set_parent(world, graph, parent);
    }
    return (entity2) {
        graph,
        last_node
    };
}
