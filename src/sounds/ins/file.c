void spawn_file_type_sounds(ecs* world) {
#ifdef zox_sdl
    file_type_sound = spawn_file_type(world, "sounds", ".wav", 0);
    zox_add(file_type_sound, SoundFile);
#endif
    files_hashmap_sounds = create_string_hashmap(1);
}

static void sound_file_register_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity file = it->entities[i];
        files_sounds = realloc(files_sounds, sizeof(entity) * (sound_files_count + 1));
        files_sounds[sound_files_count++] = file;
        const char* path = zox_getv(file, FolderPath);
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
        string_hashmap_add(files_hashmap_sounds, new_string_data(filename), file);
    }
}
