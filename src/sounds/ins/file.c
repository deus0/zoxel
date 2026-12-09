void spawn_files_sounds(ecs* world, entity manager) {
#ifdef zox_sdl
    char* path = concat_file_path(resources_path, directory_sounds);
    FileList files = get_files(path, 0);
    free(path);
    sound_files_count = files.count;
    files_sounds = malloc(sizeof(entity) * files.count);
    files_hashmap_sounds = create_string_hashmap(files.count);
    for (int i = 0; i < files.count; i++) {
        zox_instance(prefab_sound_filepath);
        zox_set_parent(world, e, manager);
        zox_add(e, SoundFile);
        zox_add(e, Loading);
        set_FolderPath(world, e, files.files[i]);
        files_sounds[i] = e;
        string_hashmap_add(files_hashmap_sounds, new_string_data(files.filenames[i]), e);
    }
    free_files(&files);
#else
    (void) world;
    (void) manager;
#endif
}
