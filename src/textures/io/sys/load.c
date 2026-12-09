void texture_file_load_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FolderPath);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(FolderPath, path);
        TextureData texture = { 0 };
        int2 size = int2_zero;
        if (ends_with(path->value, ".bmp") || ends_with(path->value, ".BMP")) {
            load_texture_from_bmp(path->value, &texture, &size);
        } else if (ends_with(path->value, ".png") || ends_with(path->value, ".PNG")) {
            load_texture_from_png(path->value, &texture, &size);
        }
        if (texture.value) {
            zox_set_ptr(e, TextureData, texture);
            dispose_TextureData(&texture);
            zox_set(e, TextureSize, { size });
        }
        file_loaded(world, e);
    }
    zox_sys_on_end();
} zoxd_system(texture_file_load_system);
