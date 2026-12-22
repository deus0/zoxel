byte toggle_camera_mode(ecs *world, entity camera) {
    byte mode = zox_getv(camera, CameraState);
    if (mode == zox_camera_state_first_person) {
        mode = zox_camera_state_third_person;
    } else if (mode == zox_camera_state_third_person) {
        mode = zox_camera_state_topdown;
    } else {
        mode = zox_camera_state_first_person;
    }
    set_camera_mode(world, camera, mode);
    return mode;
}

void player_toggle_camera_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity player = get_input_action_player(world, e);
        const entity camera = zox_get_link(world, player, CameraLink);
        if (!devices_get_pressed_this_frame(button->value) || !zox_valid(camera)) {
            continue;
        }
        const byte mode = toggle_camera_mode(world, camera);
        const entity crosshair = zox_get_child_by_id(world, zox_get_link(world, player, CanvasLink), zox_id(Crosshair));
        if (zox_valid(crosshair)) {
            zox_set_tag(crosshair, Invisible, mode != zox_camera_state_first_person);
        }
    }
    zox_sys_on_end();
} zoxd_system(player_toggle_camera_system);
