// a log's new lines on its player's screen, the oldest first, one each game_log_interval however many came at once
void game_log_show_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(EventTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(EventTime, wait);
        if (wait->value > 0) {
            wait->value -= zox_delta_time;
            continue;
        }
        const ordered_children entries = zox_get_ordered_children(world, e);
        int next = entries.length;
        while (next && zox_has(entries.value[next - 1], GameLogNew)) {
            next--;
        }
        const entity player = zox_get_link(world, zox_get_parent(world, e), PlayerLink);
        if (next == entries.length || !zox_valid(player)) {
            continue;
        }
        const entity entry = entries.value[next];
        char* text = get_zext_text(zox_get(entry, TextData));
        spawn_game_log_line(world, player, game_log_entry_kind(world, entry), text);
        free(text);
        zox_remove(entry, GameLogNew);
        wait->value = game_log_interval;
    }
    zox_sys_on_end();
} zoxd_system(game_log_show_system);
