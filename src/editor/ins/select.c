// Selecting and opening: what a click on an entity, New > Graph, a right click's menu and Files share
// the open hierarchy keeps the selected row in view (HierarchyReveal), from once a new one's first fill is done
static void hierarchy_reveal_delayed(ecs* world, entity e) {
    const entity list = hierarchy_list_open;
    if (zox_valid(list) && zox_valid(e)) {
        zox_add(list, HierarchyReveal);
        zox_add(list, Dirty);
    }
}

// e selected: the inspector's target, its hierarchy row highlighted and scrolled to (the hierarchy opened if closed)
void editor_select(ecs* world, entity player, entity canvas, entity e) {
    inspector_select_target(world, player, e);
    if (!zox_valid(zox_get_child_by_id(world, canvas, zox_id(HierarchyUI)))) {
        spawn_window_hierarchy(world, canvas, player, 0);
    }
    delay_event(world, &hierarchy_reveal_delayed, e, 0);
}

// a graph opened in the nodegraph window once spawned (its NodeGraph is there after the merge)
static void editor_graph_open_delayed(ecs* world, entity graph) {
    const entity canvas = get_editor_canvas(world);
    if (canvas && zox_valid(graph)) {
        spawn_nodegraph_window(world, canvas, graph);
    }
}

// graph opened (a new or loaded one: the next frame) and selected
void editor_open_graph(ecs* world, entity player, entity canvas, entity graph) {
    delay_event(world, &editor_graph_open_delayed, graph, 0);
    editor_select(world, player, canvas, graph);
}
