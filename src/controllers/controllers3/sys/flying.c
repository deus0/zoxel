// NOTE: Allows player to fly up or down when flymode is active
void player_fly_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity character = zox_get_link(world, e, CharacterLink);
        if (!zox_valid(character) || !zox_has(character, Character3) || zox_has(character, DisableMovement) ||
            !zox_has(character, FlyMode) || !zox_getv(character, FlyMode))
        {
            continue;
        }
        const entity camera = zox_get_link(world, character, CameraLink);
        if (zox_valid(camera) && zox_getv(camera, CameraState) == zox_camera_state_free) {
            continue;
        }
        const int way = !!devices_get_pressed(get_input_button(world, e, zox_id(ActionRise))) -
            !!devices_get_pressed(get_input_button(world, e, zox_id(ActionSink)));
        if (way) {
            zox_getm(character, Acceleration3D)->value.y += way * fly_run_acc_y;
        }
    }
    zox_sys_on_end();
} zoxd_system(player_fly_system);
