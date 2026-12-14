entity spawn_prefab_inspector(ecs *world, entity p) {
    zox_prefab_child(p);
    zox_prefab_name("inspector");
    zox_add(e, EditorElement);
    zox_setv(e, ElementFontSize, 16);
    return e;
}

entity spawn_prefab_nodegraph_window(ecs *world, entity p) {
    zox_prefab_child(p);
    zox_prefab_name("nodegraph_window");
    zox_add(e, EditorElement);
    zox_add(e, NodegraphUI);
    zox_setv(e, ElementFontSize, 16);
    zox_setv(e, NodegraphRedraw, 0);
    return e;
}
