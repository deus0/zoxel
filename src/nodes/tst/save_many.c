static void node_save_many_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "wide graph");
    char name[64];
    memset(name, 'a', sizeof(name) - 1);
    name[sizeof(name) - 1] = 0;
    const entity long_name = spawn_node_variable(world, graph, name);
    zox_setv(long_name, IntValue, -2701);
    zox_setv(long_name, NodegraphPlace, ((int2) { -248, 913 }));
    for (int i = 0; i < 1100; i++) {
        char label[24];
        snprintf(label, sizeof(label), "value %d", i);
        const entity value = spawn_node_variable(world, graph, label);
        zox_setv(value, IntValue, i);
    }
    const entity snapshot = spawn_node_snapshot(world, graph, long_name);
    const char* path = zox_tst_path("wide.graph");
    const byte saved = save_nodegraph(world, graph, path);
    const entity loaded = saved ? load_nodegraph(world, 0, path) : 0;
    zox_tst_check(loaded, "large graph did not round trip");
    if (loaded) {
        const entity first = find_node_variable(world, loaded, name);
        const entity last = find_node_variable(world, loaded, "value 1099");
        zox_tst_check(first && zox_getv(first, IntValue) == -2701 &&
            last && zox_getv(last, IntValue) == 1099 &&
            zox_get_children_count(world, loaded) == 1101,
            "file limits lost the full name or trailing variables");
        zox_tst_check(first && zox_has(first, NodegraphPlace) &&
            int2_equals(zox_getv(first, NodegraphPlace), (int2) { -248, 913 }),
            "the persistent layout hint did not round trip");
        zox_delete(loaded);
    }
    zox_tst_check(zox_alive(snapshot), "saving changed the live snapshot");
    zox_delete(graph);
}
