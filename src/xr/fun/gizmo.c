// XR debug hands (doc/design/vr.md Controllers): with no body (the menus, the roam) each tracked device drawn as a
//  gizmo of lines at its grip, hidden once there's a body
//  - a controller: its handle and its ring over the top
//  - a hand (hand tracking: the pipe's mode hands): its palm (the wrist to each knuckle) and five fingers of two
//    segments, curled as tracked (xr_hands_curls: XrFingers, or the script's; a hand device's joints later)
//  - sized by the wearer (XR Height), a hand's parts in shares of their height; coloured as the ui's text
#define xr_gizmo_lines 15
#define xr_gizmo_palm_length 0.055f     // shares of the wearer's height: the wrist to the knuckles
#define xr_gizmo_palm_breadth 0.047f
#define xr_gizmo_finger 0.025f          // a finger's segment
#define xr_gizmo_handle 0.06f           // a controller's handle
#define xr_gizmo_ring 0.03f             // its ring's half width
entity xr_gizmos[2][xr_gizmo_lines];

static void xr_gizmos_spawn(ecs* world, byte hand) {
    const color c = style_font(world, zox_id(Button));
    for (byte k = 0; k < xr_gizmo_lines; k++) {
        if (!zox_valid(xr_gizmos[hand][k])) {
            xr_gizmos[hand][k] = spawn_line3_alpha(world, float3_zero, float3_zero, 2, 0, c);
        }
    }
}

// a line in the device's frame (its pose, scale its size), from a to b
static void xr_gizmo_line(ecs* world, byte hand, byte k, float3 origin, float4 rotation, float scale, float3 a, float3 b) {
    a = float3_add(origin, float4_rotate_float3(rotation, float3_scale(a, scale)));
    b = float3_add(origin, float4_rotate_float3(rotation, float3_scale(b, scale)));
    zox_setv(xr_gizmos[hand][k], LineData3D, ((float6) { a.x, a.y, a.z, b.x, b.y, b.z }));
}

// a controller in its grip's frame (OpenXR's: the handle along z, its top -z): the handle, a square ring over the top
static byte xr_gizmo_controller(ecs* world, byte hand, float3 origin, float4 rotation, float scale) {
    const float h = xr_gizmo_handle / 2, r = xr_gizmo_ring;
    xr_gizmo_line(world, hand, 0, origin, rotation, scale, (float3) { 0, 0, h }, (float3) { 0, 0, -h });
    const float3 corners[4] = { { -r, -r, -h }, { r, -r, -h }, { r, r, -h }, { -r, r, -h } };
    for (byte i = 0; i < 4; i++) {
        xr_gizmo_line(world, hand, 1 + i, origin, rotation, scale, corners[i], corners[(i + 1) % 4]);
    }
    return 5;
}

// a hand in its frame (fingers along -z, the thumb up, the palm's centre at the origin): the wrist to each knuckle,
//  each finger's two segments bent toward the palm by its curl (a quarter turn each closed)
static byte xr_gizmo_hand(ecs* world, byte hand, float3 origin, float4 rotation, float scale, const float* curls) {
    const float l = xr_gizmo_palm_length, b = xr_gizmo_palm_breadth;
    const float3 palm = { hand == xr_hand_right ? -1 : 1, 0, 0 };
    const float3 wrist = { 0, 0, l / 2 };
    byte k = 0;
    for (byte f = 0; f < 5; f++) {
        const float3 knuckle = f ? (float3) { 0, b / 2 - (f - 1) * b / 3, -l / 2 } : (float3) { 0, b / 2, l / 4 };
        const float3 along = f ? (float3) { 0, 0, -1 } : float3_normalize((float3) { 0, 1, -1 });
        xr_gizmo_line(world, hand, k++, origin, rotation, scale, wrist, knuckle);
        float3 joint = knuckle;
        for (byte s = 1; s <= 2; s++) {
            const float turn = curls[f] * s * (float) M_PI / 2;
            const float3 way = float3_add(float3_scale(along, cosf(turn)), float3_scale(palm, sinf(turn)));
            const float3 next = float3_add(joint, float3_scale(way, xr_gizmo_finger));
            xr_gizmo_line(world, hand, k++, origin, rotation, scale, joint, next);
            joint = next;
        }
    }
    return k;
}

// a side's gizmo this frame: its device's shape at its grip while tracked with no body, the rest of its lines folded
//  away (none drawn with a body)
void xr_gizmo_update(ecs* world, byte hand) {
    xr_gizmos_spawn(world, hand);
    xr_body_frame frame;
    const byte body = xr_controller_frame(world, &frame);
    byte used = 0;
    if (!body && xr_hand_tracked[hand]) {
        const float3 origin = xr_body_frame_point(frame, xr_hand_tracked_position[hand]);
        const float4 grip = quaternion_rotate(frame.rotation, xr_hand_tracked_rotation[hand]);
        const float scale = frame.scale * xr_player_height;
        if (xr_script_hands) {
            float curls[5];
            xr_hands_curls(world, hand, curls);
            used = xr_gizmo_hand(world, hand, origin, quaternion_rotate(grip, xr_grip_to_hand()), scale, curls);
        } else {
            used = xr_gizmo_controller(world, hand, origin, grip, scale);
        }
    }
    for (byte k = used; k < xr_gizmo_lines; k++) {
        zox_setv(xr_gizmos[hand][k], LineData3D, ((float6) { 0 }));
    }
}
