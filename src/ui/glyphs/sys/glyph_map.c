// a glyph map's cells, each a glyph of the font style in use drawn as a glyph's texture is (glyph_draw): its lines the
//  mask's outline channel, what they close in its fill's (as texture_stack_values gives a glyph, a mask)
void glyph_map_draw_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const entity style = get_font_style_using();
    entity fonts[256];
    const uint count = zox_valid(style) ? zox_get_children(world, style, fonts, 256) : 0;
    const color line = { 0, texture_mask_base, 0, 255 };
    const color fill = { texture_mask_base, 0, 0, 255 };
    zox_sys_begin();
    zox_sys_in(TextureSize);
    zox_sys_in(FontThickness);
    zox_sys_in(OutlineThickness);
    zox_sys_out(TextureData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TextureSize, size);
        zox_sys_i(FontThickness, thickness);
        zox_sys_i(OutlineThickness, outline);
        zox_sys_o(TextureData, data);
        const int2 cell = { size->value.x / glyph_map_columns, size->value.y / glyph_map_rows };
        if (cell.x <= 0 || cell.y <= 0) {
            continue;
        }
        resize_TextureData(data, size->value.x * size->value.y);
        color pixels[cell.x * cell.y];
        for (int j = 0; j < glyph_map_cells; j++) {
            glyph_draw(world, j < (int) count ? fonts[j] : 0, pixels, cell, line, fill, thickness->value,
                outline->value, zox_has(e, CentredGlyph));
            const int2 at = { (j % glyph_map_columns) * cell.x, (j / glyph_map_columns) * cell.y };
            tilemap_blit(data->value, size->value, at, pixels, cell, cell);
        }
        zox_remove(e, GenerateGlyphMap);
        zox_add(e, TextureDirty);
    }
    zox_sys_on_end();
} zoxd_system(glyph_map_draw_system);
