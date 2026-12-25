// a button on a dialogue's footer: Next, or a choice (its NodeLink the option it picks)
entity spawn_dialogue_button(ecs* world, entity footer, const char* text, int2 position, float2 anchor, byte alignment,
    byte font_size)
{
    const entity2 e2 = spawn_button(world, prefab_button, footer, text, position, int2_zero, anchor, alignment, font_size,
        byte2_single(4 * ui_scale), style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)),
        style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
    const entity e = e2.x;
    // over the footer: a window's layers are set as it stacks (a choice comes later)
    const byte layer = zox_has(footer, Layer) ? zox_getv(footer, Layer) + 1 : 0;
    zox_setv(e, Layer, layer);
    zox_setv(e2.y, Layer, layer + 1);
    zox_add(e, DialogueButton);
    zox_setv(e, MeshAlignment, alignment);
    zox_setv(e, ClickEvent, &on_click_dialogue_button);
    return e;
}

// a line's choices (the option nodes it links) as buttons across the footer, returns how many
byte spawn_dialogue_choices(ecs* world, entity footer, entity node) {
    clear_dialogue_choices(world, footer);
    entity options[8];
    byte count = 0;
    for (uint i = 0; count < 8; i++) {
        const entity next = zox_get_link_index(world, node, NodeLink, i);
        if (!next) {
            break;
        }
        if (zox_has(next, DialogueOptionNode)) {
            options[count++] = next;
        }
    }
    for (byte i = 0; i < count; i++) {
        // each in its share of the footer, smaller than Next so two fit
        const float2 anchor = { (2 * i + 1.0f) / (2 * count), 0.5f };
        const entity button = spawn_dialogue_button(world, footer, zox_getv(options[i], ZoxName), int2_zero, anchor,
            zox_alignment_centre, 9 * ui_scale);
        zox_link(world, button, NodeLink, options[i]);
        if (!i) {
            zox_add(button, NavigationStart);
        }
        ui_pop_in(world, button);
    }
    if (count) {
        // a gamepad moves off Next (hidden) to the first choice, as it does into a window just opened
        zox_add(zox_get_parent_by_id(world, footer, zox_id(Window)), NavigationPending);
    }
    return count;
}

// its speech's margin in its body, before ui_scale
#define dialogue_text_margin 6

entity spawn_dialogue_ui(
    ecs* world,
    entity canvas,
    entity character,
    entity target)
{
    int2 canvas_size = zox_getv(canvas, LayoutSize);
    int2 size = (int2) {
        canvas_size.x * 0.69f,
        canvas_size.y * 0.17f
    };
    byte header_font_size = 14 * ui_scale;
    byte speech_font_size = 9 * ui_scale;
    byte button_font_size = 12 * ui_scale;
    // its footer's height, its buttons on it (spawn_window_footer)
    const byte2 button_padding = byte2_single(4 * ui_scale);
    const int footer_margin = 2 * ui_scale;
    const int footer_height = button_font_size + button_padding.y * 2 + footer_margin * 2;
    // at least its footer and two lines of text tall (its margins and padding round them), on a small screen
    const int text_min_height = 2 * (speech_font_size + default_line_padding) + (6 + 2) * 2 * ui_scale;
    size.y = int_max(size.y, footer_height + text_min_height);
    // int2 canvas_size = zox_getv(canvas, LayoutSize);
    float2 position_anchor = (float2) { 0.5f, 0.84f };
    char header_text[64];
    name_text(zox_valid(target) ? zox_getv(target, ZoxName) : zox_valid(character) ? zox_getv(character, ZoxName) : "???",
        header_text, sizeof(header_text));
    byte2 header_padding = (byte2) { 10 * ui_scale, 4 * ui_scale };
    // its body the text, a footer under it for its buttons (a strip of its own, they don't overlap)
    size.y -= footer_height;
    entity footer = 0;
    entity3 e3 = spawn_window_footer(
        world,
        prefab_window,
        prefab_body,
        header_text,
        canvas,
        int2_zero,
        size,
        position_anchor,
        header_font_size,
        header_padding,
        &on_closed_dialogue_ui,
        footer_height,
        &footer);
    entity e = e3.x;
    entity body = e3.z;
    zox_add(e, DialogueUI);
    // Speech Text
    {
        entity parent = body;
        const char* text = "";
        // its body's top left: it stays there as the window resizes (dialogue_ui_layout_event fits its box)
        float2 position_anchor = (float2) { 0, 1 };
        int2 text_margins = int2_single(dialogue_text_margin * ui_scale);
        int2 position = { text_margins.x, -text_margins.y };
        byte alignment = zox_alignment_top_left;
        byte2 padding = (byte2) {
            4 * ui_scale,
            2 * ui_scale
        };
        // TODO: Text should be positioned based on alignment
        entity text_ui = spawn_text(
            world,
            prefab_dialogue_text,
            parent,
            position,
            position_anchor,
            speech_font_size,
            alignment,
            padding,
            text,
            style_font(world, zox_id(Button)),
            style_font_outline(world, zox_id(Button)));
        zox_set_unique_name(text_ui, "dialogue_text");
        // inside the margins, lines wrap to it (dialogue_speech_system)
        zox_setv(text_ui, LayoutSize, int2_sub(size, int2_multiply1(text_margins, 2)));
        zox_link(world, e, DialogueLabel, text_ui);
    }
    // Next, on the footer's right (a line with choices shows their buttons instead, spawn_dialogue_choices)
    spawn_dialogue_button(world, footer, "Next", (int2) { -footer_margin, 0 }, (float2) { 1, 0.5f }, zox_alignment_right,
        button_font_size);
    return e;
}
