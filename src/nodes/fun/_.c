// links a node to its next, and makes the next its child: graphs are trees built forward (each node linked
//  once, by the one before it), so deleting a graph's root (a child of its realm or model) deletes it all
//  - only the root was a child before, the rest leaked when a game ended (tst end_game_cleanup)
// a stacked graph's node changed (linked, wired, removed): its stack compiled again at its next run
void node_graph_edited(ecs* world, entity node) {
    while (zox_valid(node) && !zox_has(node, NodeGraph)) {
        node = zox_get_parent(world, node);
    }
    if (zox_valid(node) && zox_has(node, GraphStack)) {
        zox_getm(node, GraphStack)->count = 0;
    }
}

void new_link_single_node(ecs* world, entity e, entity e2) {
    node_graph_edited(world, e);
    zox_link(world, e, NodeLink, e2);
    zox_set_parent_non_fragment(world, e2, e);
    // NodeLinks links = (NodeLinks) { 0 };
    // add_to_NodeLinks(&links, e2);
    // zox_set_ptr(e, NodeLinks, links);
}

#include "graph.c"
#include "stack.c"
#include "repeat.c"
#include "save.c"
