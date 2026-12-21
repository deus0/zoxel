#define window_header_icon_inset 6
#define window_title_least 2 / 3     // a title hides below this share of its font size

entity spawn_header(
    ecs *world,
    entity parent,
    int2 position,
    int2 size,
    float2 anchor,
    const char* text,
    int font_size,
    byte2 padding,
    byte is_close_button,
    void* close_event)
{
    int string_length = strlen(text);
    int2 text_position = int2_zero;
    float2 text_anchor = (float2) { 0, 0.5f };
    if (!is_close_button) {
        // Centre Alignment
        text_position.x = 0;
        text_anchor.x = 0.5f;
    } else {
        // Left Alignment
        text_position.x = ((font_size * string_length) / 2) + padding.x / 2;
    }
    zox_instance(ui_prefab_for(world, prefab_header, parent));
    zox_name("header");
    zox_set_parent_non_fragment(world, e, parent);
    link_element_style(world, e, zox_id(Header));
    ui_layer3_set(world, e, parent);
    zox_setv(e, LayoutPosition, position);
    zox_setv(e, LayoutSize, size);
    zox_setv(e, Anchor, anchor);
    zox_link(world, e, DraggedLink, parent);
    {
        // its title fits the header (window_header_fit keeps its width as the window resizes)
        const entity text_e = spawn_text(
            world,
            prefab_text,
            e,
            text_position,
            text_anchor,
            font_size,
            zox_alignment_centre,
            padding,
            text,
            style_font(world, zox_id(Header)),
            style_font_outline(world, zox_id(Header)));
        zox_add(text_e, TextFit);
        zox_setv(text_e, TextFitFontSize, font_size);
        zox_setv(text_e, TextFitMinSize, font_size * window_title_least);
        zox_setv(text_e, TextFitWidth, size.x);
    }
    if (is_close_button) {
        spawn_close_button(world, e, font_size, padding.y, (ClickEvent) { close_event });
    }
    return e;
}

// an icon left of its title: the title sits after it, and hides when too narrow to read (TextFitMinSize), the icon
//  stays. window_header_fit sizes it to its header (in a deferred spawn the header can't be read yet)
entity window_header_icon(ecs* world, entity canvas, entity header, entity texture) {
    const entity icon = spawn_image(world, prefab_element, header, canvas, int2_zero, int2_one, (float2) { 0, 0.5f },
        0, 0, texture);
    zox_add(icon, HeaderIcon);
    return icon;
}
