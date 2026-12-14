// a glyph's texture by its graph's glyph node (ins/graph.c): its character (GlyphIndex) from the font style in use,
//  its lines its outline ("outline"), what they close in its fill ("fill"), centred if it's a CentredGlyph
void glyph_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    ecs* world = run->world;
    const entity style = get_font_style_using();
    entity fonts[256];
    const uint count = zox_valid(style) ? zox_get_children(world, style, fonts, 256) : 0;
    const byte index = zox_getv(e, GlyphIndex);
    clear_texture(data->value, size, nothing_font_color);
    if (index >= count || !zox_valid(fonts[index]) || !zox_has(fonts[index], FontData)) {
        return;
    }
    const FontData* font = zox_get(fonts[index], FontData);
    byte2 centred[font->length];
    if (zox_has(e, CentredGlyph)) {
        centre_font_data(font->value, font->length, centred);
    }
    generate_font_texture(data->value, size, zox_has(e, CentredGlyph) ? centred : font->value, font->length,
        texture_input_color(run, zox_id(PinColor), color_white), texture_input_color(run, zox_id(PinFill), color_white),
        zox_getv(e, FontThickness), zox_getv(e, OutlineThickness), font_point_padding, nothing_font_color);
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
