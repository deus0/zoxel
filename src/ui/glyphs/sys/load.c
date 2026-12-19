void font_file_load_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
#ifdef zox_lib_ttf
        FT_Library library;
        if (!FT_Init_FreeType(&library)) {
            const char* raw_directory = raw_path ? raw_path : zox_repo_raw();
            char* directory = concat_file_path(raw_directory, directory_fonts);
            char* slash = concat_file_path(directory, character_slash);
            char* path = concat_file_path(slash, default_font_ttf);
            FT_Face face;
            if (!FT_New_Face(library, path, 0, &face)) {
                const float4 bounds = get_face_bounds(face);
                iter children = zox_children(world, e);
                int glyph_index = 0;
                while (zox_children_next(children)) {
                    for (int j = 0; j < children.count; j++, glyph_index++) {
                        const entity glyph = children.entities[j];
                        const char charcode = convert_to_ascii((byte) glyph_index);
                        if (charcode < 33 || charcode > 126) {
                            continue;
                        }
                        const FT_GlyphSlot slot = get_glyph(face, charcode);
                        int length = 0;
                        byte2* points = slot ? glyph_to_points(slot, bounds, &length) : NULL;
                        if (points && length) {
                            set_font_direct(world, glyph, points, (byte) (length > 255 ? 255 : length));
                        }
                    }
                }
                FT_Done_Face(face);
            }
            free(path);
            free(slash);
            free(directory);
            FT_Done_FreeType(library);
        }
#else
        char* directory = concat_file_path(resources_path, directory_fonts);
        char* slash = concat_file_path(directory, character_slash);
        char* path = concat_file_path(slash, "monocraft.zox");
        FILE* file = fopen(path, "rb");
        if (file) {
            SaveDataFontStyle data;
            if (fread(&data, sizeof(SaveDataFontStyle), 1, file)) {
                iter children = zox_children(world, e);
                int glyph_index = 0;
                while (zox_children_next(children)) {
                    for (int j = 0; j < children.count && glyph_index < data.length; j++, glyph_index++) {
                        const SaveDataFont* font = &data.fonts[glyph_index];
                        if (glyph_index == zox_ascii_space) {
                            set_font(world, children.entities[j], font_space, font_space_length);
                        } else if (font->length) {
                            set_font(world, children.entities[j], font->points, font->length);
                        }
                    }
                }
            }
            fclose(file);
        }
        free(path);
        free(slash);
        free(directory);
#endif
        file_loaded(world, e);
    }
    zox_sys_on_end();
} zoxd_system(font_file_load_system);
