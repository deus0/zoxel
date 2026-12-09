void shader_file_load_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FolderPath);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(FolderPath, path);
        const entity manager = zox_get_parent(world, e);
        const int ubo_limit = zox_getv(manager, ShaderUboLimit);
        char* source = load_file_shader_source(path->value, ubo_limit);
        if (source) {
            set_file_shader(world, e, source);
        }
        file_loaded(world, e);
    }
    zox_sys_on_end();
} zoxd_system(shader_file_load_system);
