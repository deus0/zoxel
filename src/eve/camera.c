// zoxel's camera: F2 or a right stick pushed changes its mode (it opens in zox_game_camera_mode, controllers3)
//  - ActionCameraMode is the game's own action (doc/engine/inputs.md)
zox_tag(ActionCameraMode);

void spawn_actions_zoxel(ecs* world) {
    zoxd_tag(ActionCameraMode);
    add_input_action(world, zox_id(ActionCameraMode), 1, 0);
    bind_key(world, zox_id(MapGameplay), zox_id(ActionCameraMode), zox_key_F2);
    bind_button(world, zox_id(MapGameplay), zox_id(ActionCameraMode), zox_btn_right_stick_push);
}

// pressed: from first person to third, from any other back to first
static void camera_mode_zoxel_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity player = get_input_action_player(world, it->entities[i]);
        const entity camera = zox_get_link(world, player, CameraLink);
        if (zox_valid(camera)) {
            set_player_camera_mode(world, player, zox_getv(camera, CameraState) == zox_camera_state_first_person ?
                zox_camera_state_third_person : zox_camera_state_first_person);
        }
    }
}
