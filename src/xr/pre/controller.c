// XR controllers, a device a hand (fun/controller.c)
entity xr_controllers[2];
entity xr_hand_cubes[2];        // debug hands: a cube on each hand's aim while there's no body (menus), fun/controller.c
entity prefab_xr_controller;
byte xr_navigating = 0;          // the right hand navigates (its stick, A), a fallback to the rays: L3 R3 toggle it
entity xr_hand_rays[2];         // each hand's ray, a thin line from its aim (fun/controller.c xr_hand_ray)
byte xr_hand_rays_over[2];       // its ray on the player's own ui, drawn over it (eye_render.c xr_eye_uis)
#define xr_hand_cube_size 0.03f

entity spawn_prefab_xr_controller(ecs* world) {
    zox_prefab_child(prefab_device);
    zox_prefab_name("xr_controller");
    zox_add(e, XrController);
    zox_add(e, Gamepad);
    zox_setv(e, XrHand, 0);
    zox_setv(e, XrFingers, float4_zero);
    zox_setv(e, Target, 0);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, float4_identity);
    zox_set(e, RaycastVoxelData, { 0 });    // its hand's voxel ray in play (fun/controller.c xr_hand_rays_sync)
    zox_add(e, ElementRaycaster);
    return e;
}

// a hand's buttons, as gamepad buttons: the right A B (and RB RT), the left X Y start (and LB LT)
entity spawn_xr_controller(ecs* world, entity player, byte hand) {
    zox_instance(prefab_xr_controller);
    zox_name(hand == xr_hand_left ? "xr_controller_left" : "xr_controller_right");
    zox_set_parent(world, e, player);
    zox_setv(e, XrHand, hand);
    const byte right = hand == xr_hand_right;
    const byte buttons[] = {
        right ? zox_btn_a : zox_btn_x,
        right ? zox_btn_b : zox_btn_y,
        right ? zox_btn_rb : zox_btn_lb,
        right ? zox_btn_rt : zox_btn_lt,
        zox_btn_start,
    };
    const byte count = right ? 4 : 5;
    for (byte i = 0; i < count; i++) {
        spawn_device_button(world, prefab_zevice_button, e, buttons[i], i);
    }
    spawn_zevice_stick(world, e, hand, hand);
    spawn_zevice_pointer(world, prefab_zevice_pointer, e, 0, 0);
    // the hands point at the ui (their rays) and click (their triggers); the right one navigates it (its stick, A) as a
    //  fallback, off unless xr_navigating (fun/controller.c xr_navigator_set)
    if (!right) {
        // LT's uses (a door, bed, chest, talking) on its own ray, for its character (fun/controller.c xr_hand_rays_sync)
        zox_setv(e, TriggerActionB, 0);
    }
    if (right) {
        if (xr_navigating) {
            prefab_add_navigator(world, e);
        }
        zox_add(e, RightHand);
    }
    return e;
}

// a hand's debug cube, spawned once its shader's on the gpu (the controllers spawn before it)
entity xr_hand_cube(ecs* world, byte hand) {
    if (!zox_valid(xr_hand_cubes[hand]) && zox_valid(shader_basic3) && zox_getv(shader_basic3, ShaderGPULink).x) {
        xr_hand_cubes[hand] = spawn_cube(world, prefab_cube, float3_zero, xr_hand_cube_size);
        if (zox_valid(xr_hand_cubes[hand])) {
            zox_setv(xr_hand_cubes[hand], Color, (hand == xr_hand_left ? (color) { 80, 160, 255, 255 } : (color) { 255, 140, 60, 255 }));
        }
    }
    return xr_hand_cubes[hand];
}

void xr_spawn_controllers(ecs* world, entity player) {
    for (byte i = 0; i < 2; i++) {
        xr_controllers[i] = spawn_xr_controller(world, player, i);
        xr_hand_rays[i] = spawn_line3c(world, float3_zero, float3_zero, 2, 0, (color_rgb) { 255, 255, 255 });
    }
}

