// XR debug hands (doc/design/vr.md Controllers): with no body (the menus, the roam) each tracked device drawn as a
//  gizmo of lines, hidden once there's a body
//  - a hand (its joints tracked: fun/joints.c): a line a bone, the wrist to each finger's base, then joint to joint
//    to its tip (24), and one across the knuckles (the index's to the pinky's), posed as tracked
//  - else a controller at its grip: its handle and its ring over the top
//  - in the frame tracked poses are put in (the roam's with no body), coloured as the ui's text
#define xr_gizmo_lines 25               // a hand's: the thumb's 4 bones, each finger's 5, the knuckles' line
#define xr_gizmo_handle 0.06f           // shares of the wearer's height: a controller's handle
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

static inline void xr_gizmo_set(ecs* world, byte hand, byte k, float3 a, float3 b) {
    zox_setv(xr_gizmos[hand][k], LineData3D, ((float6) { a.x, a.y, a.z, b.x, b.y, b.z }));
}

// a hand's line k as its two joints: each finger's bones in turn, the wrist to its base then joint to joint, then
//  the knuckles' (the index's proximal to the pinky's)
static void xr_gizmo_bone(byte k, byte* a, byte* b) {
    *a = xr_joint_first(1) + 1;
    *b = xr_joint_first(4) + 1;
    for (byte f = 0; f < 5; f++) {
        const byte count = xr_joint_count(f);
        if (k < count) {
            *b = xr_joint_first(f) + k;
            *a = k ? *b - 1 : xr_joint_wrist;
            return;
        }
        k -= count;
    }
}

// a hand as its joints: a line a bone, put in the frame
static byte xr_gizmo_hand(ecs* world, byte hand, xr_body_frame frame, const xr_hand_joints* joints) {
    for (byte k = 0; k < xr_gizmo_lines; k++) {
        byte a, b;
        xr_gizmo_bone(k, &a, &b);
        xr_gizmo_set(world, hand, k, xr_body_frame_point(frame, joints->position[a]),
            xr_body_frame_point(frame, joints->position[b]));
    }
    return xr_gizmo_lines;
}

// a controller in its grip's frame (OpenXR's: the handle along z, its top -z): the handle, a square ring over the top
static byte xr_gizmo_controller(ecs* world, byte hand, xr_body_frame frame) {
    const float3 origin = xr_body_frame_point(frame, xr_hand_tracked_position[hand]);
    const float4 rotation = quaternion_rotate(frame.rotation, xr_hand_tracked_rotation[hand]);
    const float scale = frame.scale * xr_player_height;
    const float h = xr_gizmo_handle / 2, r = xr_gizmo_ring;
    const float3 points[6] = { { 0, 0, h }, { 0, 0, -h }, { -r, -r, -h }, { r, -r, -h }, { r, r, -h }, { -r, r, -h } };
    float3 at[6];
    for (byte i = 0; i < 6; i++) {
        at[i] = float3_add(origin, float4_rotate_float3(rotation, float3_scale(points[i], scale)));
    }
    xr_gizmo_set(world, hand, 0, at[0], at[1]);
    for (byte i = 0; i < 4; i++) {
        xr_gizmo_set(world, hand, 1 + i, at[2 + i], at[2 + (i + 1) % 4]);
    }
    return 5;
}

// a side's gizmo this frame: a hand while its joints are tracked (joints, else NULL), a controller while its grip is,
//  with no body; the rest of its lines folded away (none drawn with a body)
void xr_gizmo_update(ecs* world, byte hand, const xr_hand_joints* joints) {
    xr_gizmos_spawn(world, hand);
    xr_body_frame frame;
    const byte body = xr_controller_frame(world, &frame);
    byte used = 0;
    if (!body && joints) {
        used = xr_gizmo_hand(world, hand, frame, joints);
    } else if (!body && xr_hand_tracked[hand]) {
        used = xr_gizmo_controller(world, hand, frame);
    }
    for (byte k = used; k < xr_gizmo_lines; k++) {
        zox_setv(xr_gizmos[hand][k], LineData3D, ((float6) { 0 }));
    }
}
