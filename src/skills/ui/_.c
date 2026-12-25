
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"

void import_skills_ui(ecs* world) {
    zox_module(skills_ui);
    zox_components_skills_ui(world);
    zox_systems_skills_ui(world);
    spawn_data_frame_style(world, zox_id(SkillFrame), zox_id(Skill), (color) { 60, 130, 210, 255 });
    add_taskbar_button(world, (TaskbarData) {
        .index = 4,
        .spawn = &spawn_player_menu_skills,
        .component_id = zox_id(MenuSkills),
        .texture_name = "taskbar_skills",
        .tooltip_text = "Skillbook"
    });
}
