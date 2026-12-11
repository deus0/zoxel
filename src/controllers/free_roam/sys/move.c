void free_camera_move_system(iter* it) {
    zox_sys_on_begin();
    double movement_power = zox_delta_time;
    movement_power *= movement_multiplier;
#ifdef zox_web
    movement_power *= 10.0f;
#endif
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity camera = zox_get_link(world, e, CameraLink);
        if (!zox_valid(camera) ||
            !zox_has(camera, Roaming)
        ) {
            continue;
        }
        /*byte camera_state = zox_getv(camera->value, CameraState);
        if (camera_state != zox_camera_state_free) {
            continue;
        }*/
        float3 movement = { 0, 0, 0 };
        entity devices[zox_children_capacity];
        uint length = zox_get_children_by_id(world, e, devices, zox_children_capacity, zox_id(Device));
        for (uint j = 0; j < length; j++) {
            entity e2 = devices[j];
            if (zox_has(e2, Disabled)) {
                continue;
            }
            if (zox_has(e2, Keyboard) && !player_terminal_open(world, e)) {
                if (keyboard_key_down(world, e2, zox_key_a)) movement.x += -1;
                if (keyboard_key_down(world, e2, zox_key_d)) movement.x += 1;
                if (keyboard_key_down(world, e2, zox_key_w)) movement.z = -1;
                if (keyboard_key_down(world, e2, zox_key_s)) movement.z += 1;
                if (keyboard_key_down(world, e2, zox_key_q)) movement.y += -1;
                if (keyboard_key_down(world, e2, zox_key_e)) movement.y = 1;
                if (keyboard_key_down(world, e2, zox_key_left_shift)) {
                    movement.x *= free_camera_run_multiplier;
                    movement.y *= free_camera_run_multiplier;
                    movement.z *= free_camera_run_multiplier;
                }
            }
        }
        if (movement.x == 0 && movement.y == 0 && movement.z == 0) {
            continue;
        }
        movement = float3_scale(movement, movement_power);
        float4 rotation = zox_getv(camera, Rotation3D);
        Position3D* position = zox_getm(camera, Position3D);
        position->value =
            float3_add(position->value,
                float4_rotate_float3(rotation, movement));
    }
    zox_sys_on_end();
} zoxd_system(free_camera_move_system);
