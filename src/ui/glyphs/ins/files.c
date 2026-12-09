void spawn_files_fonts(ecs* world, entity manager) {
    zox_font_style_default = spawn_font_style(world, prefab_font_style);
    zox_set_parent(world, zox_font_style_default, manager);
    zox_font_style_monocraft = spawn_font_style(world, prefab_font_style);
    zox_set_parent(world, zox_font_style_monocraft, manager);
    zox_add(zox_font_style_monocraft, TTFFontStyle);
    zox_add(zox_font_style_monocraft, FontFile);
    zox_add(zox_font_style_monocraft, Loading);
    set_FolderPath(world, zox_font_style_monocraft, resources_path);
}
