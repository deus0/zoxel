byte files_are_ready(ecs* world, entity app) {
    iter it = zox_children(world, app);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, FileManager)) {
                return zox_has(e, FilesReady);
            }
        }
    }
    return 0;
}

void file_loaded(ecs* world, entity file) {
    zox_remove(file, Loading);
    zox_add(file, Loaded);
}
