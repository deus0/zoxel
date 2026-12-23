#include "show.c"

void zox_systems_logs_ui(ecs* world) {
    zox_system_1(
        game_log_show_system,
        zoxp_spawn,
        [out] events.EventTime,
        [none] logs.GameLog
    );
}
