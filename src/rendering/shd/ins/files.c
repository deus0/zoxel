void spawn_file_types_shaders(ecs* world) {
    files_hashmap_shaders = create_string_hashmap(64);
    files_count_shaders = 0;
#ifndef zox_headless
    const entity vertex = spawn_file_type(world, "shaders", ".vert", 1);
    const entity fragment = spawn_file_type(world, "shaders", ".frag", 1);
    zox_add(vertex, ShaderFile);
    zox_add(fragment, ShaderFile);
#endif
}

static void shader_file_manager_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity manager = it->entities[i];
        zox_set(manager, ShaderUboLimit, { zox_get_safe_ubo_size() });
        // before any shader's source is made (its header, view.glsl's zox_eye); only with XR on: its 3D programs then
        //  draw only into two view targets
        zox_gpu_multiview_wanted &= zox_xr_active;
        zox_gpu_multiview_start();
        char* path = concat_file_path(resources_path, directory_shaders);
        load_shader_view(path);
        free(path);
    }
}

static void shader_file_register_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity file = it->entities[i];
        const char* path = zox_getv(file, FolderPath);
        const char* slash = strrchr(path, '/');
        const char* backslash = strrchr(path, '\\');
        const char* filename = slash ? slash + 1 : path;
        if (backslash && backslash + 1 > filename) {
            filename = backslash + 1;
        }
        string_hashmap_add(files_hashmap_shaders, new_string_data(filename), file);
        files_count_shaders++;
    }
}
