static void spawn_files_textures_path(ecs* world, entity manager, const char* root) {
    if (!root) {
        return;
    }
    char* path = concat_file_path(root, directory_textures);
    FileList files = get_files(path, 0);
    free(path);
    files_textures = realloc(files_textures, sizeof(entity) * (files_count_textures + files.count));
    for (int i = 0; i < files.count; i++) {
        zox_instance(prefab_texture);
        zox_set_parent(world, e, manager);
        zox_set_unique_name(e, files.filenames[i]);
        zox_add(e, TextureFile);
        zox_add(e, Loading);
        set_FolderPath(world, e, files.files[i]);
        const int index = files_count_textures + i;
        files_textures[index] = e;
        string_hashmap_add(files_hashmap_textures, new_string_data(files.filenames[i]), e);
    }
    files_count_textures += files.count;
    free_files(&files);
}

void spawn_files_textures(ecs* world, entity manager) {
    files_count_textures = 0;
    files_textures = NULL;
    files_hashmap_textures = create_string_hashmap(64);
    spawn_files_textures_path(world, manager, resources_path);
    spawn_files_textures_path(world, manager, resources_path_game);
}
