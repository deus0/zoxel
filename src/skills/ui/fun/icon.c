// Checks if can place icon in skill frame
byte can_place_icon_in_skill_frame(ecs* world, entity frame, entity data) {
    if (!zox_valid(frame)) {
        return 0;
    } else if (!zox_has(frame, SkillFrame)) {
        return 1;
    } else if (zox_valid(data)) {
        return zox_has(data, Skill);
    } else {
        return 1;
    }
}

void data_ui_skill_event(ecs* world, ClickEventData event) {
    const entity mouse = get_player_data_mouse(world, event.clicker);
    if (!zox_valid(mouse)) {
        return;
    }
    const entity data = zox_get_link(world, mouse, DataLink);
    if (zox_valid(data) && !zox_has(data, Skill)) {
        return;
    }
    data_ui_click_transfer(world, mouse, event.clicked);
}
