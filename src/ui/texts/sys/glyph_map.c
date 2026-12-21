// a glyph mapped text's letter: shown, with a cell in the map (new lines and spaces aren't, as with glyph entities)
static inline byte text_glyph_mapped(byte glyph) {
    return !is_skip_zigel(glyph) && glyph < glyph_map_cells;
}

// a glyph mapped text's mesh (TextGlyphMap), when its text changes: a quad a letter, placed and sized as its glyph
//  entities would be (calculate_position, its font size, in its canvas's metres as layout3 places them), its uvs the
//  letter's cell in its look's glyph map; the map found by its look, or spawned the first time (main thread), linked
//  as its texture (MeshTextureLink); its colours its font's, the map a mask (FillColor, OutlineColor)
void text_glyph_map_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    uint looks[8];      // maps spawned this run: not found by glyph_map_find until the merge
    entity spawned[8];
    int spawned_count = 0;
    zox_sys_begin();
    zox_sys_in(TextData);
    zox_sys_in(TextFontSize);
    zox_sys_in(TextAlignment);
    zox_sys_in(TextPadding);
    zox_sys_in(TextResolution);
    zox_sys_out(MeshIndicies);
    zox_sys_out(MeshVertices);
    zox_sys_out(MeshUVs);
    zox_sys_out(MeshColors);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TextData, text);
        zox_sys_i(TextFontSize, font_size);
        zox_sys_i(TextAlignment, alignment);
        zox_sys_i(TextPadding, padding);
        zox_sys_i(TextResolution, resolution);
        zox_sys_o(MeshIndicies, indicies);
        zox_sys_o(MeshVertices, vertices);
        zox_sys_o(MeshUVs, uvs);
        zox_sys_o(MeshColors, colors);
        const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas3));
        if (!zox_valid(canvas)) {
            continue;
        }
        if (!zox_valid(zox_get_link(world, e, MeshTextureLink))) {
            const uint look = glyph_map_look(int_max(resolution->value, font_texture_min_size),
                zox_getv(e, FontThickness), zox_getv(e, OutlineThickness), zox_has(e, CentredGlyph));
            entity map = glyph_map_find(world, look);
            for (int j = 0; j < spawned_count && !map; j++) {
                map = looks[j] == look ? spawned[j] : 0;
            }
            if (!map) {
                map = spawn_glyph_map(world, look);
                if (spawned_count < 8) {
                    looks[spawned_count] = look;
                    spawned[spawned_count++] = map;
                }
            }
            zox_link(world, e, MeshTextureLink, map);
        }
        const float2 canvas_size = int2_to_float2(zox_getv(canvas, LayoutSize));
        const float3 scale = zox_has(canvas, Scale3) ? zox_getv(canvas, Scale3) :
            (zox_has(canvas, Scale1) ? float3_single(zox_getv(canvas, Scale1)) : float3_one);
        const float2 metres = { scale.x / canvas_size.y, scale.y / canvas_size.y };
        int count = 0;
        for (uint j = 0; j < text->length; j++) {
            count += text_glyph_mapped(text->value[j]);
        }
        resize_MeshVertices(vertices, count * 4);
        resize_MeshUVs(uvs, count * 4);
        resize_MeshColors(colors, count * 4);
        resize_MeshIndicies(indicies, count * 6);
        int quad = 0;
        for (uint j = 0; j < text->length; j++) {
            const byte glyph = text->value[j];
            if (!text_glyph_mapped(glyph)) {
                continue;
            }
            const int2 at = calculate_position(text->value, text->length, j, font_size->value, alignment->value,
                padding->value, default_line_padding);
            const float2 cell = { glyph % glyph_map_columns, glyph / glyph_map_columns };
            for (int k = 0; k < 4; k++) {
                const float2 corner = square_vertices[k];
                vertices->value[quad * 4 + k] = (float3) { (at.x + corner.x * font_size->value) * metres.x,
                    (at.y + corner.y * font_size->value) * metres.y, 0 };
                uvs->value[quad * 4 + k] = (float2) { (cell.x + corner.x + 0.5f) / glyph_map_columns,
                    (cell.y + corner.y + 0.5f) / glyph_map_rows };
                colors->value[quad * 4 + k] = color_glow(color_rgb_white, 0);   // no glow, as an element3's
            }
            for (int k = 0; k < 6; k++) {
                indicies->value[quad * 6 + k] = quad * 4 + square_indicies[k];
            }
            quad++;
        }
        zox_setv(e, FillColor, zox_getv(e, FontFillColor));
        zox_setv(e, OutlineColor, zox_getv(e, FontOutlineColor));
        if (zox_has(e, TextRenderEnabler)) {
            zox_set_tag(e, Invisible, !count);
        }
        zox_add(e, MeshDirty);
    }
    zox_sys_on_end();
} zoxd_system(text_glyph_map_system);
