void spawn_files_voxes(ecs* world, entity manager) {
    char* path = concat_file_path(resources_path, directory_voxes);
    FileList files = get_files(path, 0);
    free(path);
    files_voxes_count = files.count;
    files_voxes = malloc(sizeof(entity) * files.count);
    files_hashmap_voxes = create_string_hashmap(files.count);
    for (int i = 0; i < files.count; i++) {
        const char* filepath = files.files[i];
        const size_t length = strlen(filepath);
        if (length < 4 || strcmp(filepath + length - 4, ".vox")) {
            files_voxes[i] = 0;
            continue;
        }
        vox_file data = { 0 };
        if (read_vox(filepath, &data) == EXIT_FAILURE || !data.chunks) {
            dispose_vox_file(&data);
            files_voxes[i] = 0;
            continue;
        }
        byte depth = pick_node_depth(data.chunks[0].size.xyz);
        const byte made_depth = read_vox_import_depth(filepath);
        if (made_depth && made_depth < vox_import_depth) {
            depth = vox_import_depth;
        }
        dispose_vox_file(&data);
        char name[128];
        snprintf(name, sizeof(name), "vox_file_%s", files.filenames[i]);
        entity file = spawn_vox_lods(world, manager, name, depth, NULL);
        zox_add(file, VoxFile);
        zox_add(file, Loading);
        set_FolderPath(world, file, filepath);
        files_voxes[i] = file;
        string_hashmap_add(files_hashmap_voxes, new_string_data(files.filenames[i]), file);
    }
    free_files(&files);
}
