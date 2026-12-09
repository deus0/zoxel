void imports_files_ready_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    for (int i = 0; i < it->count; i++) {
        const entity manager = it->entities[i];
        const entity app = zox_get_parent(world, manager);
        if (!zox_valid(app)) {
            continue;
        }
        if (rendering_initialized) {
            process_shaders(world);
        }
        zox_add(manager, ShadersCompiled);
        zox_add(app, ShadersCompiled);
    }
    zox_sys_on_end();
} zoxd_system(imports_files_ready_system);

void imports_shaders_ready_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_add(e, ShadersReady);
    }
    zox_delete(zox_id(imports_files_ready_system));
    zox_delete(it->system);
    zox_sys_on_end();
} zoxd_system(imports_shaders_ready_system);
