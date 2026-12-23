#include "list.c"

void zox_events_logs_ui(ecs* world) {
    zox_on_add(game_log_list_event, [none] logs_ui.GameLogList, [none] core.Dirty);
    zox_on_add(game_log_lists_event, [none] logs.GameLogEntry);
}
