// a font's glyph drawn on a texture, cleared first: its lines line, what they close in fill, centred or not (a glyph's
//  texture, glyph_step; a glyph map's cell, glyph_map_draw_system)
void glyph_draw(ecs* world, entity font, color* data, int2 size, color line, color fill, byte thickness, byte outline,
    byte centred)
{
    clear_texture(data, size, nothing_font_color);
    if (!zox_valid(font) || !zox_has(font, FontData)) {
        return;
    }
    const FontData* points = zox_get(font, FontData);
    byte2 centred_points[points->length];
    if (centred) {
        centre_font_data(points->value, points->length, centred_points);
    }
    generate_font_texture(data, size, centred ? centred_points : points->value, points->length, line, fill,
        thickness, outline, font_point_padding, nothing_font_color);
}

// a glyph's texture by its graph's glyph node (ins/graph.c): its character (GlyphIndex) from the font style in use,
//  its lines its outline ("outline"), what they close in its fill ("fill"), centred if it's a CentredGlyph
void glyph_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    ecs* world = run->world;
    const entity style = get_font_style_using();
    entity fonts[256];
    const uint count = zox_valid(style) ? zox_get_children(world, style, fonts, 256) : 0;
    const byte index = zox_getv(e, GlyphIndex);
    glyph_draw(world, index < count ? fonts[index] : 0, data->value, size,
        texture_input_color(run, zox_id(PinColor), color_white), texture_input_color(run, zox_id(PinFill), color_white),
        zox_getv(e, FontThickness), zox_getv(e, OutlineThickness), zox_has(e, CentredGlyph));
}

// glyphs' graph, every glyph's: its character drawn (glyph_step: its lines "outline", what they close in
//  "fill"); a mask (TextureMask), coloured as it's drawn by its FillColor and OutlineColor
entity glyph_graph;

entity spawn_glyph_graph(ecs* world) {
    const entity graph = texture_graph(world, "texture_glyph");
    texture_graph_color(world, graph, "fill", color_white);
    texture_graph_color(world, graph, "outline", color_black);
    entity last = 0;
    const entity glyph = texture_graph_node(world, graph, &last, zox_id(GlyphNode));
    texture_node_wire(world, graph, glyph, zox_id(PinFill), "fill");
    texture_node_wire(world, graph, glyph, zox_id(PinColor), "outline");
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    add_texture_step(zox_id(GlyphNode), glyph_step);
    return graph;
}
