// the log on screen: its new lines at the bottom left (ins/line.c), its window off the taskbar (ins/window.c)
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"

void import_logs_ui(ecs* world) {
    zox_module(logs_ui);
    zox_components_logs_ui(world);
    zox_styles_logs_ui(world);
    zox_systems_logs_ui(world);
    zox_events_logs_ui(world);
    add_taskbar_button(world, (TaskbarData) {
        .index = 7,
        .spawn = &spawn_player_menu_game_log,
        .component_id = zox_id(MenuGameLog),
        .texture_name = "taskbar_log",
        .tooltip_text = "Log"
    });
}
