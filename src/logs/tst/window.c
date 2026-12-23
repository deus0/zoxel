// tst: game_log_window, the log's window shows its filter's lines and follows new ones
//  - 30 lines, every third an item: opened it ends at the newest; Items picked it shows only items, the newest last
//  - a combat line added doesn't change it, an item does: its last row; scrolled up it stays on its line as one comes
//  - run: bash bsh/tst.sh game_log_window
static int zox_tst_glw_stage;
static entity zox_tst_glw_character, zox_tst_glw_window, zox_tst_glw_newest, zox_tst_glw_top;

// the window's list's lines in order, how many
static int zox_tst_glw_shown(ecs* world, entity list, entity* shown) {
    entity slots[UINT8_MAX + 1];
    const int count = get_list_children_ordered(world, list, slots, UINT8_MAX + 1);
    int lines = 0;
    for (int i = 0; i < count && i < zox_getv(list, ListVisible); i++) {
        const entity entry = zox_get_link(world, slots[i], RowTargetLink);
        if (entry) {
            shown[lines++] = entry;
        }
    }
    return lines;
}

static byte zox_tst_game_log_window_ready(ecs* world) {
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    zox_tst_progress(zox_tst_glw_stage);
    zox_tst_waiting = "the log's window";
    const entity player = zox_get_link(world, canvas, PlayerLink);
    if (zox_tst_glw_stage == 0) {
        zox_tst_glw_character = zox_new();
        zox_set_link(world, zox_tst_glw_character, PlayerLink, player);
        zox_set_link(world, player, CharacterLink, zox_tst_glw_character);
        spawn_game_log(world, zox_tst_glw_character, player);
        for (int i = 0; i < 90; i++) {
            zox_tst_glw_newest = game_log_add(world, zox_tst_glw_character, i % 3 ? zox_id(GameLogCombat) : zox_id(GameLogItem),
                "a line", 0);
        }
        zox_tst_glw_window = spawn_player_menu_game_log(world, player);
        zox_tst_glw_stage = 1;
        return 0;
    }
    const entity view = zox_get_link(world, zox_tst_glw_window, ScrollviewLink);
    const entity list = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
    entity shown[UINT8_MAX + 1];
    const int count = zox_valid(list) ? zox_tst_glw_shown(world, list, shown) : 0;
    if (!count) {
        return 0;
    }
    if (zox_tst_glw_stage == 1) {
        zox_tst_waiting = "the newest line last";
        const entity tab = get_window_tab(world, zox_tst_glw_window, 2);
        if (shown[count - 1] != zox_tst_glw_newest || !zox_valid(tab)) {
            return 0;
        }
        zox_tst_click(world, player, tab);
        zox_tst_glw_stage = 2;
        return 0;
    }
    int others = 0;
    for (int i = 0; i < count; i++) {
        others += !zox_has(shown[i], GameLogItem);
    }
    if (zox_tst_glw_stage == 2) {
        zox_tst_waiting = "only items shown";
        if (others) {
            return 0;
        }
        zox_tst_glw_newest = game_log_add(world, zox_tst_glw_character, zox_id(GameLogItem), "an item", 0);
        game_log_add(world, zox_tst_glw_character, zox_id(GameLogCombat), "a hit", 0);
        zox_tst_glw_stage = 3;
        return 0;
    }
    zox_tst_check(!others, "[%i] of the filter's lines aren't items", others);
    if (zox_tst_glw_stage == 3) {
        zox_tst_waiting = "the new item last";
        if (shown[count - 1] != zox_tst_glw_newest) {
            return 0;
        }
        scrollview_scroll(world, view, 2);
        zox_tst_glw_stage = 4;
        return 0;
    }
    if (zox_tst_glw_stage == 4) {
        zox_tst_waiting = "the list scrolled up";
        if (shown[count - 1] == zox_tst_glw_newest) {
            return 0;
        }
        zox_tst_glw_top = shown[0];
        game_log_add(world, zox_tst_glw_character, zox_id(GameLogItem), "another", 0);
        zox_tst_glw_stage = 5;
        return 0;
    }
    zox_tst_check(shown[0] == zox_tst_glw_top, "a new line moved the list scrolled up");
    return 1;
}
