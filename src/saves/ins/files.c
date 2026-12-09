entity spawn_file_manager(ecs* world, entity app) {
    entity e = zox_new();
    zox_name("file_manager");
    zox_set_parent(world, e, app);
    zox_add(e, FileManager);
    return e;
}
