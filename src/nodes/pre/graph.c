entity spawn_prefab_nodegraph(ecs *world) {
    zox_prefab();
    zox_prefab_name("nodegraph");
    zox_add(e, NodeGraph);
    return e;
}
