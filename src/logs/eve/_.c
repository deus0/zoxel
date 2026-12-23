// a line added: the oldest past game_log_max go
static void game_log_entry_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const ordered_children entries = zox_get_ordered_children(world, zox_get_parent(world, it->entities[i]));
        for (int j = 0; j < entries.length - game_log_max; j++) {
            zox_delete(entries.value[j]);
        }
    }
}

void zox_events_game_log(ecs* world) {
    zox_on_add(game_log_entry_event, [none] logs.GameLogEntry);
}
