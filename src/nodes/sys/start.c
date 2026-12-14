void node_start_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeStart);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NodeStart, pending);
        if (!pending->value) {
            continue;
        }
        zox_getm(e, NodeStart)->value = 0;
        // get start link
        entity start_node = zox_get_link(world, e, NodeLink);
        // started on a graph (spawned in a system its tag lands on the merge, so its spawner couldn't tell): its
        //  first start, the graph linked for its variables
        if (zox_valid(start_node) && zox_has(start_node, NodeGraph)) {
            zox_link(world, e, NodeGraphLink, start_node);
            start_node = zox_get_link(world, start_node, NodeLink);
        }
        if (!zox_valid(start_node)) {
            // Finished Node Tree!
            zox_loge("Invalid Start Node in Tree [%s]",
                zox_sys_e_name);
            continue;
        }
        // NOTE: exclusive, replaces the previous node
        //  - never unlink first, unlink + link in one deferred batch loses the link
        zox_link(world, e, CurrentNodeLink, start_node);
        zox_add(e, ProcessStart);   // its links and variables there from its spawn: modules set its variables
        zox_setv(e, NodeBegin, 1);
        zox_add(e, Dirty);
        if (dbg_log) {
            zox_log("Process [%s] Begins at [%s]",
                zox_sys_e_name,
                zox_getn(start_node));
        }
    }
    zox_sys_on_end();
} zoxd_system(node_start_system);

void node_begin_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeBegin);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NodeBegin, pending);
        if (!pending->value) {
            continue;
        }
        zox_getm(e, NodeBegin)->value = 0;
        zox_add(e, Begin);
    }
    zox_sys_on_end();
} zoxd_system(node_begin_system);
