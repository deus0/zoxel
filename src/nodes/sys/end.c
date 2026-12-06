void exit_node_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeExit);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NodeExit, pending);
        if (pending->value && zox_has(e, Exit)) {
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(exit_node_system);
