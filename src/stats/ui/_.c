
byte level_label_show_experience = 0;

#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"

void import_statsui(ecs* world) {
    zox_module(statsui);
    zox_components_stats_ui(world);
    zox_styles_stats_ui(world);
    spawn_data_frame_style(world, zox_id(StatFrame), zox_id(Stat), (color) { 90, 180, 110, 255 });
    zox_systems_stats_ui(world);
    spawn_prefabs_ui_stats(world);
    zox_events_stats_ui(world);
    add_taskbar_button(world, (TaskbarData) {
        .index = 2,
        .spawn = &spawn_player_menu_stats,
        .component_id = zox_id(MenuStats),
        .texture_name = "taskbar_stats",
        .tooltip_text = "Status"
    });
    // who your character is: name, level, title, race, class, job, clan
    add_taskbar_button(world, (TaskbarData) {
        .index = 11,
        .spawn = &spawn_player_menu_id,
        .component_id = zox_id(MenuId),
        .texture_name = "taskbar_id",
        .tooltip_text = "Identity"
    });
}
