void spawn_files_shaders(ecs* world, entity manager) {
    zox_set(manager, ShaderUboLimit, { zox_get_safe_ubo_size() });
    char* path = concat_file_path(resources_path, directory_shaders);
    load_shader_view(path);
    FileList files = get_files(path, 1);
    free(path);
    files_shaders = malloc(sizeof(entity) * files.count);
    files_hashmap_shaders = create_string_hashmap(files.count);
    for (int i = 0; i < files.count; i++) {
        const char* filename = files.filenames[i];
        const size_t length = strlen(filename);
        if (length > 5 && !strcmp(filename + length - 5, ".glsl")) {
            files_shaders[i] = 0;
            continue;
        }
        zox_instance(prefab_file_shader);
        zox_set_parent(world, e, manager);
        zox_add(e, ShaderFile);
        zox_add(e, Loading);
        set_FolderPath(world, e, files.files[i]);
        files_shaders[i] = e;
        string_hashmap_add(files_hashmap_shaders, new_string_data(filename), e);
    }
    files_count_shaders = files.count;
    free_files(&files);
}
