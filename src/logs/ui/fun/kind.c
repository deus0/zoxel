#define game_log_kinds 4

// the kinds, as the window's filters order them
static inline entity game_log_kind_at(byte index) {
    const entity kinds[game_log_kinds] = { zox_id(GameLogCombat), zox_id(GameLogItem), zox_id(GameLogLevel), zox_id(GameLogQuest) };
    return kinds[index];
}

static inline entity game_log_entry_kind(ecs* world, entity entry) {
    for (byte i = 0; i < game_log_kinds; i++) {
        if (zox_has_id(entry, game_log_kind_at(i))) {
            return game_log_kind_at(i);
        }
    }
    return zox_id(Header);
}

// each kind's text colour, the engine's neutral defaults (a game sets its own from its theme)
void zox_styles_logs_ui(ecs* world) {
    const color fonts[game_log_kinds] = { { 214, 170, 160, 255 }, { 170, 205, 170, 255 }, { 220, 210, 150, 255 }, { 165, 190, 220, 255 } };
    for (byte i = 0; i < game_log_kinds; i++) {
        const entity style = spawn_element_style(world, game_log_kind_at(i), color_clear, color_clear);
        set_style_fonts(world, style, fonts[i], (color) { 20, 20, 20, 255 });
    }
}
