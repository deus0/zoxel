void files_ready_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        byte loading = 0;
        iter children = zox_children(world, e);
        while (zox_children_next(children) && !loading) {
            for (int j = 0; j < children.count; j++) {
                loading |= zox_has(children.entities[j], Loading);
            }
        }
        if (!loading) {
            zox_add(e, FilesReady);
        }
    }
    zox_sys_on_end();
} zoxd_system(files_ready_system);
