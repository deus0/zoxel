void spawn_file_type_voxes(ecs* world) {
    const entity type = spawn_file_type(world, "voxes", ".vox", 0);
    zox_add(type, VoxFile);
    files_hashmap_voxes = create_string_hashmap(1);
}

static void vox_file_initialize_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity file = it->entities[i];
        const char* path = zox_getv(file, FolderPath);
        vox_file data = { 0 };
        if (read_vox(path, &data) == EXIT_FAILURE || !data.chunks) {
            dispose_vox_file(&data);
            continue;
        }
        byte depth = pick_node_depth(data.chunks[0].size.xyz);
        const byte made_depth = read_vox_import_depth(path);
        if (made_depth && made_depth < vox_import_depth) {
            depth = vox_import_depth;
        }
        char name[128];
        snprintf(name, sizeof(name), "vox_file_%s", path);
        const entity model = spawn_vox_lods(world, file, name, depth, NULL);
        zox_link(world, file, AssetLink, model);
        dispose_vox_file(&data);
    }
}

static void vox_file_register_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity model = zox_get_link(world, it->entities[i], AssetLink);
        if (!zox_valid(model)) {
            continue;
        }
        const char* path = zox_getv(it->entities[i], FolderPath);
        const char* slash = strrchr(path, '/');
        const char* backslash = strrchr(path, '\\');
        const char* basename = slash ? slash + 1 : path;
        if (backslash && backslash + 1 > basename) {
            basename = backslash + 1;
        }
        char filename[128];
        snprintf(filename, sizeof(filename), "%s", basename);
        char* extension = strrchr(filename, '.');
        if (extension) {
            *extension = 0;
        }
        string_hashmap_add(files_hashmap_voxes, new_string_data(filename), model);
    }
}
