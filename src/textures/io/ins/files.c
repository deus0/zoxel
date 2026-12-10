entity file_type_texture_bmp;
entity file_type_texture_png;

void spawn_file_types_textures(ecs* world) {
    file_type_texture_bmp = spawn_file_type(world, "textures", ".bmp", 0);
    file_type_texture_png = spawn_file_type(world, "textures", ".png", 0);
    zox_add(file_type_texture_bmp, TextureFile);
    zox_add(file_type_texture_png, TextureFile);
    files_hashmap_textures = create_string_hashmap(64);
}

static void texture_file_register_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity file = it->entities[i];
        const TextureData* pixels = zox_get(file, TextureData);
        if (!pixels || !pixels->length || !pixels->value) {
            // An unsupported or failed image must not shadow a loaded file with the same basename.
            continue;
        }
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
        zox_set_unique_name(file, filename);
        string_hashmap_add(files_hashmap_textures, new_string_data(filename), file);
    }
}
