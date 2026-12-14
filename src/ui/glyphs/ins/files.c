void spawn_file_type_fonts(ecs* world) {
    zox_font_style_default = spawn_font_style(world, prefab_font_style);
    const char* filename = ".zox";
#ifdef zox_lib_ttf
    filename = default_font_ttf;
#endif
    const entity type = spawn_file_type(world, "fonts", filename, 0);
    zox_add(type, FontFile);
    zox_add(type, TTFFontStyle);
    zox_set_link(world, type, FontLink, zox_get_link(world, prefab_font_style, FontLink));
#ifdef zox_lib_ttf
    zox_add(type, FileUseRaw);
#endif
}

static void font_file_initialize_event(iter* it) {
    zox_sys_world();
    const entity prefab_font = zox_get_link(world, prefab_font_style, FontLink);
    for (int i = 0; i < it->count; i++) {
        const entity style = it->entities[i];
        zox_font_style_monocraft = style;
        if (!zox_get_children_count(world, style)) {
            for (int j = 0; j < font_styles_length; j++) {
                spawn_font(world, style, prefab_font, font_question_mark, font_question_mark_length);
            }
        }
    }
}

// the font loaded: its glyph maps drawn again with it
static void font_file_loaded_event(iter* it) {
    zox_sys_world();
    zox_each_add(GlyphMap, GenerateGlyphMap);
}
