// XR controllers as input devices, one a hand, each a device (inputs) with its pose, so the ui navigates and
//  clicks, and the device mode switches, as a gamepad's do, without the rest of the engine knowing about XR
//  (doc/plans/xr.md step 3)
//  - the state is the device's: its zevices (a stick, buttons) and its pose (Position3D, Rotation3D, the hand's aim in
//      the world: the roam's body, then the hand), written each frame from the runtime (fun/runtime.c: a headset's,
//      openxr/runtime.c, or the simulator's, sim/); the hand's grip is kept apart, for the body's hands
//  - Gamepad: the device mode they play as; the hands point (their rays) and click (their triggers) at the 3D ui
//  - DeviceNavigator: the right hand's fallback, off by default: it navigates (its stick) and A clicks; L3 and R3
//    pressed together toggle it (xr_navigator_set, doc/design/vr.md Inputs)
//  - the right hand: stick, A, B, grip (RB), trigger (RT); the left: stick, X, Y, grip (LB), trigger (LT), menu
//    (start: pauses; on a headset its menu button or Y, openxr/runtime.c)
//  - a hand's trigger (RT, LT) clicks what its ray's on (its pointer zevice), A the stick's selection; neither's the other
//  - each hand's ray drawn, a thin line from its aim to what it hits (3D ui, a block, a character), short if none
//  - in play each hand's ray is its trigger's (LT the left's, RT the right's), cast from its aim, its character's ray
//    the trigger's hand's (xr_hand_rays_sync); the head's ray only while no hand's tracked (doc/design/vr.md Inputs)
//  - sticks as SDL's gamepads have them (x flipped from OpenXR's), xr_controller_stick flips them back

// a held button's next zevice state: pressed or released this frame on a change
static inline byte xr_button_next(byte old, byte pressed) {
    const byte was_pressed = devices_get_pressed(old);
    byte next = 0;
    if (!was_pressed && pressed) {
        devices_set_pressed_this_frame(&next, 1);
    }
    if (was_pressed && !pressed) {
        devices_set_released_this_frame(&next, 1);
    }
    if (pressed) {
        devices_set_is_pressed(&next, 1);
    }
    return next;
}

// sets a held button on its zevice, pressed or released this frame on a change
//  - in place, as gamepad_extract_system: main thread readers later in zoxp_spawn (navigator_shift_system) have
//    no merge before them, a deferred set reached them a frame late, its press reset by then
void xr_controller_button(ecs* world, entity zevice, byte held) {
    const byte old = zox_getv(zevice, ZeviceButton);
    const byte next = xr_button_next(old, held);
    if (next != old) {
        zox_setm(zevice, ZeviceButton, next);
    }
}

// a hand's trigger clicks its ray's pointer (zevice_click_system: what its ray's on), only while the ray's on a 3D ui
void xr_controller_ray_click(ecs* world, entity pointer, byte trigger) {
    const byte old = zox_getv(pointer, ZevicePointer);
    const byte next = xr_button_next(old, trigger && zox_valid(zox_get_link(world, pointer, CanvasLink)));
    if (next != old) {
        zox_setm(pointer, ZevicePointer, next);
    }
}

// sets a stick, as OpenXR has it (x right, y up)
void xr_controller_stick_set(ecs* world, entity zevice, float2 stick) {
    zox_setm(zevice, ZeviceStick, ((float2) { -stick.x, stick.y }));
}

// a hand's stick, as OpenXR has it, read back from its zevice (free roam)
float2 xr_controller_stick(ecs* world, byte hand) {
    const entity device = xr_controllers[hand];
    if (!zox_valid(device)) {
        return float2_zero;
    }
    iter it2 = zox_children(world, device);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            if (zox_has(it2.entities[j], ZeviceStick)) {
                const float2 stick = zox_getv(it2.entities[j], ZeviceStick);
                return (float2) { -stick.x, stick.y };
            }
        }
    }
    return float2_zero;
}

// each hand's grip as tracked (where it holds the controller), in the room (the tracking space), kept for the hands'
//  ik (fun/hands.c): it puts them on the body after physics has moved it, where the controller entities' poses were
//  set before it moved
float3 xr_hand_tracked_position[2];
float4 xr_hand_tracked_rotation[2] = { { 0, 0, 0, 1 }, { 0, 0, 0, 1 } };
byte xr_hand_tracked[2];

void xr_hand_track(byte hand, float3 position, float4 rotation) {
    hand = hand ? 1 : 0;
    xr_hand_tracked_position[hand] = position;
    xr_hand_tracked_rotation[hand] = rotation;
    xr_hand_tracked[hand] = 1;
}

// a hand's ray drawn from its aim along its direction (its voxel ray's, xr_hand_rays_sync): to the 3D ui its ray's on
//  (its pointer's CanvasLink, ui3_raycast_system) or the block or character its voxel ray hit, the nearer, else short;
//  none while it's not tracked
//  - on the player's own ui (drawn over the world: canvas3_over_world) it reaches it through walls, drawn again over
//      the uis (xr_hand_rays_over, eye_render.c)
#define xr_hand_ray_short 0.3f
void xr_hand_ray(ecs* world, entity device, float3 origin, float3 direction, byte tracked) {
    const byte hand = zox_getv(device, XrHand) ? 1 : 0;
    const entity line = xr_hand_rays[hand];
    if (!zox_valid(line)) {
        return;
    }
    const entity pointer = zox_get_child_by_id(world, device, zox_id(ZevicePointer));
    const entity canvas = zox_valid(pointer) ? zox_get_link(world, pointer, CanvasLink) : 0;
    float distance;
    if (!zox_valid(canvas) || !ui3_ray_hit(origin, direction, zox_getv(canvas, TransformMatrix), zox_getv(canvas, LayoutSize), &distance, NULL)) {
        distance = xr_hand_ray_short;
    }
    xr_hand_rays_over[hand] = tracked && zox_valid(canvas) && canvas3_over_world(world, canvas);
    const RaycastVoxelData* voxel = zox_get(device, RaycastVoxelData);
    if (voxel->result && !xr_hand_rays_over[hand] && (!zox_valid(canvas) || voxel->distance < distance)) {
        distance = float3_distance(origin, voxel->hit);
    }
    const float3 end = tracked ? float3_add(origin, float3_scale(direction, distance)) : origin;
    zox_setv(line, LineData3D, ((float6) { origin.x, origin.y, origin.z, end.x, end.y, end.z }));
}

// each hand's aim in the world this frame (its device's pose, set deferred): its rays' (xr_hand_rays_sync)
float3 xr_hand_aim_position[2];
float4 xr_hand_aim_rotation[2] = { { 0, 0, 0, 1 }, { 0, 0, 0, 1 } };

// the controller device's pose, its aim (where it points: rays at 3D ui) in the world: tracked on top of the body
//  (the character in a game, fun/body.c, else the roam)
//  - without a body (menus, the roam) its debug hand, a cube, on it (xr_hand_cubes), smaller as its fingers close
void xr_controller_pose(ecs* world, entity device, float3 position, float4 rotation) {
    xr_body_frame frame;
    const byte body = xr_body_frame_get(world, xr_camera, xr_head_now_rotation, xr_head_now_position, &frame);
    if (!body) {
        frame.position = xr_roam.position;
        frame.rotation = free_roam_rotation(&xr_roam);
        frame.scale = 1;
    }
    const float3 world_position = xr_body_frame_point(frame, position);
    const float4 world_rotation = quaternion_rotate(frame.rotation, rotation);
    zox_setv(device, Position3D, world_position);
    zox_setv(device, Rotation3D, world_rotation);
    const byte hand = zox_getv(device, XrHand) ? 1 : 0;
    xr_hand_aim_position[hand] = world_position;
    xr_hand_aim_rotation[hand] = world_rotation;
    const entity cube = xr_hand_cube(world, zox_getv(device, XrHand) ? 1 : 0);
    if (zox_valid(cube)) {
        zox_setv(cube, Position3D, world_position);
        zox_setv(cube, Rotation3D, world_rotation);
        zox_setv(cube, Invisible, body);
        // the fingers seen: a closed hand (XrFingers) half the size
        const float4 fingers = zox_getv(device, XrFingers);
        const float closed = (fingers.x + fingers.y + fingers.z + fingers.w) / 4;
        zox_setv(cube, Scale1, xr_hand_cube_size * (1 - 0.5f * closed));
    }
}

// sticks drive the menus while one's open, so the head doesn't fly off from them
byte xr_roam_input_enabled(ecs* world) {
    const entity player = zox_players[0];
    if (!zox_valid(player)) {
        return 1;
    }
    const entity game = zox_get_link(world, player, GameLink);
    return zox_valid(game) && zox_getv(game, GameState) == zox_game_state_playing;
}

// the right hand's navigator on or off (L3 R3 together, fun/runtime.c): on, it navigates the menus open (Navigator, as
//  player_state_navigators has it), its ray off them (ui3_raycast_system); off, its selection cleared
void xr_navigator_set(ecs* world, byte on) {
    const entity device = xr_controllers[xr_hand_right];
    xr_navigating = on;
    if (!zox_valid(device)) {
        return;
    }
    raycaster_select_element(world, device, 0);
    if (on) {
        prefab_add_navigator(world, device);
        if (xr_roam_input_enabled(world)) {
            zox_remove(device, Navigator);
        }
    } else {
        zox_remove(device, Navigator);
        zox_remove(device, DeviceNavigator);
    }
}

// whether each hand's aim is tracked this frame (xr_controllers_system), the head's ray the fallback with neither
byte xr_hand_tracked[2];

// the character the hands' rays cast for (in play, with a terrain and a ray of its own), 0 if none
static entity xr_hand_rays_character(ecs* world) {
    const entity character = xr_body_character(world);
    return zox_valid(character) && zox_has(character, RaycastVoxelData) && zox_valid(zox_get_link(world, character, TerrainLink)) ? character : 0;
}

// a hand's ray this frame: cast from its aim (raycast_terrain, passing through its character) into its controller's
//  RaycastVoxelData in play, the line drawn along it
void xr_hand_raycast(ecs* world, entity device, byte hand, byte tracked) {
    xr_hand_tracked[hand] = tracked;
    const entity character = xr_hand_rays_character(world);
    RaycastVoxelData* data = zox_getm(device, RaycastVoxelData);
    data->result = 0;
    const float3 direction = float4_rotate_float3(xr_hand_aim_rotation[hand], (float3) { 0, 0, -1 });
    if (character && tracked) {
        raycast_terrain(world, character, zox_get_link(world, character, TerrainLink), xr_hand_aim_position[hand], direction, zox_getv(character, RaycastRange), data);
    }
    xr_hand_ray(world, device, xr_hand_aim_position[hand], direction, tracked);
}

// the left controller does its character's LT uses (block_activate_system, dialogue_begin_system: TriggerActionB,
//  CharacterLink) on its own ray, the character's own skipped (RaycastHanded)
static void xr_hand_left_uses(ecs* world, entity device, entity character) {
    zox_setv(device, TriggerActionB, character ? zox_getv(character, TriggerActionB) : 0);
    if (!character) {
        return;
    }
    if (zox_get_link(world, device, CharacterLink) != character) {
        zox_set_link(world, device, CharacterLink, character);
    }
}

// in play each tracked hand's ray is its trigger's: the character's ray (RT's actions) the right hand's (the left's if
//  it's lost), LT's uses the left controller's own (xr_hand_left_uses); its head's not cast (RaycastHanded, the
//  crosshair skipped); with no hand tracked the head's is
void xr_hand_rays_sync(ecs* world) {
    const entity character = xr_hand_rays_character(world);
    const entity player = zox_players[0];
    const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
    const byte handed = character && (xr_hand_tracked[0] || xr_hand_tracked[1]);
    if (zox_valid(xr_body_character(world))) {
        zox_set_tag(xr_body_character(world), RaycastHanded, handed);
    }
    if (zox_valid(camera)) {
        zox_set_tag(camera, RaycastHanded, handed);
    }
    if (zox_valid(xr_controllers[xr_hand_left])) {
        xr_hand_left_uses(world, xr_controllers[xr_hand_left], handed ? character : 0);
    }
    if (handed) {
        const byte hand = xr_hand_tracked[1] ? xr_hand_right : xr_hand_left;
        *zox_getm(character, RaycastVoxelData) = *zox_get(xr_controllers[hand], RaycastVoxelData);
    }
}
