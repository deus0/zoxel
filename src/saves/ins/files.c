entity spawn_file_type(ecs* world, const char* directory, const char* extension, byte keep_extension) {
    zox_prefab();
    zox_prefab_name("file_type");
    zox_add(e, FileType);
    set_FolderPath(world, e, directory);
    set_FileExtension(world, e, extension);
    if (keep_extension) {
        zox_add(e, FileKeepExtension);
    }
    return e;
}

static void spawn_files_of_type(ecs* world, entity manager, entity type, const char* root) {
    if (!root) {
        return;
    }
    const char* directory = zox_getv(type, FolderPath);
    char* path = concat_file_path(root, directory);
    const byte keep_extension = zox_has(type, FileKeepExtension);
    FileList files = get_files(path, keep_extension);
    free(path);
    const char* extension = zox_getv(type, FileExtension);
    for (int i = 0; i < files.count; i++) {
        if (!ends_with(files.files[i], extension)) {
            continue;
        }
        zox_instance(type);
        zox_set_parent(world, e, manager);
        zox_add(e, Asset);
        zox_link(world, e, FileTypeLink, type);
        zox_add(e, Loading);
        set_FolderPath(world, e, files.files[i]);
        zox_add(e, Initialize);
    }
    free_files(&files);
}

static void discover_asset_files(ecs* world, entity manager) {
    entity type_ids[64];
    int count = 0;
    iter types = zox_query_prefabs(world, saves.FileType);
    while (zox_query_next(types)) {
        for (int i = 0; i < types.count && count < 64; i++) {
            type_ids[count++] = types.entities[i];
        }
    }
    for (int i = 0; i < count; i++) {
        const entity type = type_ids[i];
        if (zox_has(type, FileUseRaw)) {
            spawn_files_of_type(world, manager, type, raw_path ? raw_path : "../../raw");
            continue;
        }
        spawn_files_of_type(world, manager, type, resources_path);
        if (resources_path_game && (!resources_path || strcmp(resources_path_game, resources_path))) {
            spawn_files_of_type(world, manager, type, resources_path_game);
        }
    }
}

entity spawn_file_manager(ecs* world, entity app) {
    entity e = zox_new();
    zox_name("file_manager");
    zox_set_parent(world, e, app);
    zox_add(e, FileManager);
    discover_asset_files(world, e);
    zox_add(e, Initialize);
    return e;
}
