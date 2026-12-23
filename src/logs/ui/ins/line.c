// lines at the bottom left of a player's screen (over the actionbar): its log's new ones (sys/show.c)
//  - the newest at the bottom, the ones before pushed up a line
//  - each fades out after game_log_seconds; past game_log_lines_max the oldest fades early
const double game_log_interval = 0.2;    // between lines coming up (sys/show.c)
const double game_log_seconds = 6;
const float game_log_fade_time = 1;
#define game_log_lines_max 6
#define game_log_bottom 46      // its lowest line's bottom, over the actionbar (scaled by ui_scale)
#define game_log_font_least 10  // its letters at their fewest pixels (a phone's): under it an i loses its dot

// its alpha and its children's (its text's glyphs) to nothing, the last tween deletes it
static void game_log_fade(ecs* world, entity e, float time, byte deletes) {
    if (zox_has(e, Alpha)) {
        const entity tween = zox_lerp_float_ins(e, Alpha, zox_getv(e, Alpha), 0, time);
        if (deletes) {
            zox_add(tween, AnimationDeletesTarget);
        }
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            game_log_fade(world, it.entities[i], time, 0);
        }
    }
}

void game_log_line_end(ecs* world, entity e) {
    if (zox_valid(e) && !zox_has(e, UIClosing)) {
        zox_add(e, UIClosing);
        game_log_fade(world, e, game_log_fade_time, 1);
    }
}

// a line of text in its kind's colour (its style: a log's kinds, or Header for a notice that isn't logged)
entity spawn_game_log_line(ecs* world, entity player, entity kind, const char* text) {
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas) || !text || !text[0]) {
        return 0;
    }
    const byte font_size = int_max(game_log_font_least, 5 * ui_scale);
    const byte2 padding = { 4 * ui_scale, 2 * ui_scale };
    const int2 size = { (int) strlen(text) * font_size + padding.x * 2, font_size + padding.y * 2 };
    const int margin = 8 * ui_scale;
    const int row = size.y + 2 * ui_scale;
    // over the actionbar (bottom middle, as wide as a small screen; actions comes after huds)
    const int bottom = game_log_bottom * ui_scale;
    // the ones there up a line, the oldest past the most fading early
    entity_array_d* lines = zox_children_collect(world, canvas, zox_id(GameLogLine));
    for (size_t i = 0; i < lines->size; i++) {
        const entity e = lines->data[i];
        int2 position = zox_getv(e, LayoutPosition);
        position.y += row;
        zox_setv(e, LayoutPosition, position);
        // gone by the next line, a flood's never stack up
        if (position.y > bottom + size.y / 2 + row * (game_log_lines_max - 1) && !zox_has(e, UIClosing)) {
            zox_add(e, UIClosing);
            game_log_fade(world, e, game_log_interval, 1);
        }
    }
    dispose_entity_array_d(lines);
    // its left edge at the margin (an element's position is its middle)
    const int2 position = { margin + size.x / 2, bottom + size.y / 2 };
    // a plate of its text's dark colour, no frame: words over a world, several at once
    color fill = style_font_outline(world, kind);
    fill.a = 176;
    const entity e = spawn_uic(world, prefab_element_frame, canvas, float2_zero, position, size, size,
        fill, color_clear);
    zox_setv(e, Layer, get_game_overlay_layer());
    zox_set_unique_name(e, "game_log_line");
    zox_setv(e, FrameCorner, 0);
    zox_setv(e, OutlineThickness, 0);
    zox_add(e, GameLogLine);
    const entity label = spawn_text(world, prefab_text, e, int2_zero, float2_half, font_size, zox_alignment_centre,
        byte2_zero, text, style_font(world, kind), style_font_outline(world, kind));
    zox_setv(label, Layer, get_game_overlay_layer() + 1);
    delay_event(world, &game_log_line_end, e, game_log_seconds);
    return e;
}
