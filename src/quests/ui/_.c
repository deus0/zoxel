#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"

void import_quests_ui(ecs* world) {
    zox_module(quests_ui);
    zox_components_quests_ui(world);
    zox_systems_quests_ui(world);
    spawn_data_frame_style(world, zox_id(QuestFrame), zox_id(Quest), (color) { 210, 190, 70, 255 });
    zox_events_quests_ui(world);
    add_taskbar_button(world, (TaskbarData) {
        .index = 5,
        .spawn = &spawn_player_menu_quests,
        .component_id = zox_id(MenuQuests),
        .texture_name = "taskbar_quests",
        .tooltip_text = "Questlog"
    });
}
