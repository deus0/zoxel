// The log's window: filters along its top (a tab strip over one list), its lines under them, the newest last
//  - a virtual list: only the rows that show are elements (eve/list.c fills them)
#define game_log_rows 12
#define game_log_columns 38     // characters a row shows, its time's and its text's

// a filter picked: its kind's lines (All is first), from the newest
static void on_game_log_filter(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(MenuGameLog));
    const entity view = zox_valid(window) ? zox_get_link(world, window, ScrollviewLink) : 0;
    const entity list = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
    if (!zox_valid(list)) {
        return;
    }
    const int tab = zox_getv(event.clicked, ChildIndex);
    zox_set_link(world, list, GameLogFilter, tab ? game_log_kind_at(tab - 1) : 0);
    zox_set_link(world, list, ListStartLink, zox_get_link(world, list, GameLogLink));
    zox_add(list, Dirty);
}

entity spawn_player_menu_game_log(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    const entity log = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(GameLog)) : 0;
    const char* names[] = { "All", "Combat", "Items", "Levels", "Quests" };
    const byte bar_width = window_list_bar_width / 2;
    SpawnList data = {
        .visible_count = game_log_rows,
        .font_size = 6 * ui_scale,
        .button_padding = { 4 * ui_scale, 2 * ui_scale },
        .margins = byte2_single(4 * ui_scale),
    };
    // a narrow screen's letters are smaller
    const int bar = bar_width * ui_scale;
    const int room = zox_getv(canvas, LayoutSize).x - 8 * ui_scale - bar - 2 * (data.button_padding.x + data.margins.x);
    data.font_size = int_clamp(room / game_log_columns, 4, data.font_size);
    int2 list_size = calculate_list_size(game_log_columns, data);
    list_size.x += bar;
    const int strip = window_tab_strip_height(list_size.x, game_log_kinds + 1, names, data.font_size);
    const entity3 spawned = spawn_window(world, prefab_window, prefab_body, "Log", canvas, int2_zero,
        (int2) { list_size.x, list_size.y + strip }, float2_half, 8 * ui_scale,
        (byte2) { 10 * ui_scale, 4 * ui_scale }, on_closed_taskbar_window);
    const entity window = spawned.x;
    zox_add(window, MenuGameLog);
    const entity pages = spawn_uic(world, prefab_element_frame, spawned.z, float2_half, (int2) { 0, -strip / 2 },
        list_size, list_size, color_clear, color_clear);
    zox_set_unique_name(pages, "pages");
    const entity2 view = spawn_window_list_view(world, pages, int2_zero, data, list_size, list_size, 1, bar_width,
        zox_alignment_left, NULL);
    zox_set_link(world, window, ScrollviewLink, view.x);
    spawn_window_tab_strip(world, window, spawned.z, list_size.x, strip, game_log_kinds + 1, names, NULL,
        data.font_size, 0, (ClickEvent) { on_game_log_filter });
    // last, so its Dirty finds the rest there
    zox_add(view.y, VirtualList);
    zox_add(view.y, GameLogList);
    if (log) {
        zox_set_link(world, view.y, GameLogLink, log);
        zox_set_link(world, view.y, ListStartLink, log);
    }
    zox_add(view.y, Dirty);
    return window;
}
