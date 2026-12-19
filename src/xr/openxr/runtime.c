// A headset's runtime (fun/runtime.c): OpenXR's frame, inputs and eyes
//  - the frame begins first thing (xrWaitFrame, zoxp_begin), so the frame's poses (the controllers', read in
//    zoxp_inputs_extract) are predicted for this frame's display time, the same time the eyes draw at
//  - the eyes are located last thing before drawing, the freshest head for the display time
//  - every begun frame is ended, with no layers when the runtime says not to render (openxr/frames.c)
//  - the inputs: OpenXR's actions synced once a frame, then each hand's stick, buttons, aim and grip poses
//  - a swapchain image is read top down: gl's are drawn y flipped (fun/eye_render.c), their triangles clockwise;
//    vulkan's are drawn as its frame is, already top down (openxr/vulkan.c)
// frame timing, logged every 2s (logcat, tag zoxel): where a headset's frame goes, to find what's slow
//  - wait: in xrWaitFrame (the runtime pacing us: high is fine, we're early), sim: the engine's frame between the
//    wait and the eyes, eyes: drawing both, late: frames whose display time skipped past one (dropped frames)
//  - of the eyes' time: images, acquiring and releasing their swapchain images, submit: xrEndFrame; draws: chunk meshes
//    and 3D ui elements drawn a frame, both eyes
static double xr_timing_wait = 0, xr_timing_sim = 0, xr_timing_eyes = 0, xr_timing_images = 0, xr_timing_submit = 0, xr_timing_since = 0, xr_timing_mark = 0;
static int xr_timing_frames = 0, xr_timing_late = 0;
static XrTime xr_timing_last_display = 0;
static uint xr_timing_chunks = 0, xr_timing_elements = 0, xr_timing_views = 0, xr_timing_post = 0;     // the draw counters when last logged

static inline double xr_timing_now() {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

static void xr_timing_frame_end(double eyes_start) {
    const double now = xr_timing_now();
    xr_timing_eyes += now - eyes_start;
    xr_timing_frames++;
    const XrTime display = xr_frame_state.predictedDisplayTime;
    const XrTime period = xr_frame_state.predictedDisplayPeriod;
    if (xr_timing_last_display && period > 0 && display - xr_timing_last_display > period + period / 2) {
        xr_timing_late++;
    }
    xr_timing_last_display = display;
    if (!xr_timing_since) {
        xr_timing_since = now;
    }
    if (now - xr_timing_since >= 2) {
        const float n = (float) xr_timing_frames;
        const int battery = power_percent();     // apps/fun/power.c: the headset's battery, its drain an hour
        zox_log("[XR] battery [%i%%] drain [%.1f%%/h]", battery, power_drain(battery, now));
        zox_log("[XR] fps [%.1f] (display %.1f hz) ms: wait [%.2f] sim [%.2f] eyes [%.2f], late frames [%i], of eyes: images [%.2f] submit [%.2f], draws a frame: chunks [%.0f] uis [%.0f], multiview passes [%.2f] (1: both eyes in one pass), post [%.2f] (1: one pass)",
            n / (now - xr_timing_since), period > 0 ? 1e9 / (double) period : 0,
            1000 * xr_timing_wait / n, 1000 * xr_timing_sim / n, 1000 * xr_timing_eyes / n, xr_timing_late, 1000 * xr_timing_images / n, 1000 * xr_timing_submit / n,
            (zox_drawn_chunks - xr_timing_chunks) / n, (zox_drawn_elements3 - xr_timing_elements) / n, (xr_views_drawn - xr_timing_views) / n,
            (xr_views_post_drawn - xr_timing_post) / n);
        xr_timing_chunks = zox_drawn_chunks;
        xr_timing_elements = zox_drawn_elements3;
        xr_timing_views = xr_views_drawn;
        xr_timing_post = xr_views_post_drawn;
        xr_timing_wait = xr_timing_sim = xr_timing_eyes = xr_timing_images = xr_timing_submit = 0;
        xr_timing_frames = xr_timing_late = 0;
        xr_timing_since = now;
    }
}

static double xr_timing_eyes_start = 0;

static byte xr_openxr_frame_begin(ecs* world, byte* running) {
    (void) world;
    const double wait_start = xr_timing_now();
    const byte begun = xr_frame_start(running);
    xr_timing_mark = xr_timing_now();
    xr_timing_wait += xr_timing_mark - wait_start;
    return begun;
}

// the player's height measured once a session and again on each view reset (xr_height_measured): the head above the floor (the stage space, the play area's) as eye
//  height, about 93.6% of a person's; xr_player_height (fun/scale.c) set from it, no setting, so the body fits whoever wears it
//  - a headset lying on a desk measures short, held to a person's range
#define xr_eye_height_share 0.936f

static void xr_measure_height() {
    if (xr_height_measured || stage_space == XR_NULL_HANDLE) {
        return;
    }
    XrSpaceLocation location = { .type = XR_TYPE_SPACE_LOCATION };
    if (xrLocateSpace(space, stage_space, xr_frame_state.predictedDisplayTime, &location) != XR_SUCCESS ||
        !(location.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) {
        return;
    }
    const float eyes = location.pose.position.y + xr_head_position.y;    // the local space's origin, then the head in it
    if (eyes <= 0.3f) {
        return;     // no floor yet (a stage not set up reads its origin at the head)
    }
    xr_height_measured = 1;
    const float height = eyes / xr_eye_height_share;
    xr_player_height = float_max(xr_player_height_range.x, float_min(xr_player_height_range.y, height));
    zox_log("+ [XR] eyes [%.2fm] above the floor, height [%.2fm]", eyes, xr_player_height);
}

static byte xr_openxr_locate(ecs* world, float4* head_rotation, float3* head_position, xr_eye_view eyes[2]) {
    (void) world;
    if (!xr_frame_begun || !xr_get_eyes()) {
        return 0;
    }
    // a scripted head (the control pipe: xr_script_head_on) in place of the tracked one's turn, the eyes turned about it
    //  (a headset lying on a desk, playtested remotely)
    const float4 turn = xr_script_head_on ? quaternion_rotate(quaternion_from_euler(xr_script_head_euler),
        quaternion_inverse(xr_head_rotation)) : float4_identity;
    *head_rotation = quaternion_rotate(turn, xr_head_rotation);
    *head_position = xr_head_position;
    xr_measure_height();
    for (byte i = 0; i < 2; i++) {
        const float3 eye = xr_vector_to_float3(xr_eyes[i].pose.position);
        const float3 position = float3_add(xr_head_position, float4_rotate_float3(turn, float3_sub(eye, xr_head_position)));
        const float4 rotation = quaternion_rotate(turn, xr_quaternion_to_float4(xr_eyes[i].pose.orientation));
        eyes[i] = (xr_eye_view) {
            .matrix = float4x4_transform(position, rotation),
            .fov = xr_eyes[i].fov,
            .viewport_position = float2_zero,
            .viewport_size = int2_to_float2(xr_eyes[i].image_size),
        };
    }
    return 1;
}

static byte xr_openxr_inputs(ecs* world) {
    (void) world;
    if (!xr_session_running) {
        return 0;
    }
    xr_update_input();  // its controllers asleep or gone: scripted inputs still come (xr_script_button)
    return 1;
}

static float2 xr_openxr_stick(ecs* world, byte hand) {
    (void) world;
    return float2_add(hand == xr_hand_right ? xr_get_right_stick() : xr_get_left_stick(), xr_script_stick(hand));
}

static byte xr_openxr_button(ecs* world, byte hand, byte type) {
    (void) world;
    if (xr_script_button(type)) {
        return 1;
    }
    switch (type) {
        case zox_btn_a:
        case zox_btn_x:
            return xr_get_bool(primary_action, hand);
        case zox_btn_b:
        case zox_btn_y:
            return xr_get_bool(secondary_action, hand);
        // pause: the left menu button (Y is the game menus': as a fallback for it they never opened, Quest play test)
        case zox_btn_start: return xr_get_bool(menu_action, hand);
        case zox_btn_lb:
        case zox_btn_rb:
            return xr_get_float(grip_action, hand) >= xr_trigger_cutoff;
        case zox_btn_left_stick_push:
        case zox_btn_right_stick_push:
            return xr_get_bool(stick_click_action, hand);
        case zox_btn_lt:
        case zox_btn_rt:
            return xr_get_float(trigger_action, hand) >= xr_trigger_cutoff;
        default: return 0;
    }
}

static byte xr_openxr_pose(byte hand, byte grip, float3* position, float4* rotation) {
    XrPosef pose;
    if (!xr_frame_begun) {
        return 0;
    }
    const XrTime time = xr_frame_state.predictedDisplayTime;
    if (!(grip ? xr_get_grip(hand, time, &pose) : xr_get_aim(hand, time, &pose))) {
        return 0;
    }
    *position = xr_vector_to_float3(pose.position);
    *rotation = xr_quaternion_to_float4(pose.orientation);
    return 1;
}

static byte xr_openxr_aim(ecs* world, byte hand, float3* position, float4* rotation) {
    (void) world;
    return xr_script_point(hand, position, rotation) || xr_openxr_pose(hand, 0, position, rotation);
}

// a hand's fingers off the controller: the index curls as the trigger's pulled (resting on it, a little), the thumb down
//  while it touches a button, the stick or its rest, the others as the grip's squeezed; scripted buttons on top
#define xr_finger_rest 0.3f
static float4 xr_openxr_fingers(ecs* world, byte hand) {
    (void) world;
    const byte left = hand == xr_hand_left;
    const float trigger = xr_get_float(trigger_action, hand);
    const float squeeze = xr_get_float(grip_action, hand);
    const float4 fingers = {
        xr_get_bool(thumb_touch_action, hand),
        float_max(trigger, xr_get_bool(trigger_touch_action, hand) ? xr_finger_rest : 0),
        squeeze,
        squeeze,
    };
    const float4 scripted = xr_fingers_from_buttons(
        xr_script_button(left ? zox_btn_y : zox_btn_a) || xr_script_button(left ? zox_btn_x : zox_btn_b),
        xr_script_button(left ? zox_btn_lt : zox_btn_rt),
        xr_script_button(left ? zox_btn_lb : zox_btn_rb));
    return (float4) { float_max(fingers.x, scripted.x), float_max(fingers.y, scripted.y),
        float_max(fingers.z, scripted.z), float_max(fingers.w, scripted.w) };
}

static byte xr_openxr_grip(ecs* world, byte hand, float3* position, float4* rotation) {
    (void) world;
    return xr_script_grip(hand, position, rotation) || xr_openxr_pose(hand, 1, position, rotation);
}

// a hand's joints: its hand tracker's (hand tracking: a hand, not a controller, in it), or scripted hands' (the
//  pipe's mode hands) posed at the grip from their curls
static byte xr_openxr_joints(ecs* world, byte hand, xr_hand_joints* joints) {
    if (!xr_frame_begun) {
        return 0;
    }
    if (xr_script_hands) {
        float3 position;
        float4 rotation;
        return xr_openxr_grip(world, hand, &position, &rotation) &&
            xr_hand_joints_scripted(world, hand, position, rotation, joints);
    }
    XrHandJointLocationEXT located[XR_HAND_JOINT_COUNT_EXT];
    if (!xr_get_joints(hand, xr_frame_state.predictedDisplayTime, located)) {
        return 0;
    }
    for (int i = 0; i < xr_joints; i++) {
        joints->position[i] = xr_vector_to_float3(located[i].pose.position);
    }
    return 1;
}

// the render's start: the frame's time step from its display times
static float xr_openxr_delta(ecs* world) {
    (void) world;
    xr_timing_eyes_start = xr_timing_now();
    xr_timing_sim += xr_timing_eyes_start - xr_timing_mark;
    xr_update_time();
    return delta_time;
}

static byte xr_openxr_should_render(ecs* world) {
    (void) world;
    return xr_frame_state.shouldRender;
}

static byte xr_openxr_eye_begin(ecs* world, byte i) {
    (void) world;
    const double start = xr_timing_now();
    const byte begun = xr_graphics_eye_begin(i);
    xr_timing_images += xr_timing_now() - start;
    if (!begun) {
        zox_loge("[XR] xr_graphics_eye_begin failed");
        return 0;
    }
    xr_eye_alone_layer = xr_graphics_eye_layer(i);  // its overlays kept on its layer
    return 1;
}

static void xr_openxr_eye_end(ecs* world, byte i) {
    (void) world;
    xr_eye_alone_layer = 2;
    const double start = xr_timing_now();
    xr_graphics_eye_end(i);
    xr_timing_images += xr_timing_now() - start;
}

static void xr_openxr_frame_end(ecs* world) {
    (void) world;
    const byte drew = xr_frame_begun;
    const double start = xr_timing_now();
    xr_end_frame();
    xr_timing_submit += xr_timing_now() - start;
    if (drew) {
        xr_timing_frame_end(xr_timing_eyes_start);
    }
}

const xr_runtime xr_openxr_runtime = {
    .name = "openxr",
    .frame_begin = xr_openxr_frame_begin,
    .locate = xr_openxr_locate,
    .inputs = xr_openxr_inputs,
    .stick = xr_openxr_stick,
    .button = xr_openxr_button,
    .aim = xr_openxr_aim,
    .grip = xr_openxr_grip,
    .fingers = xr_openxr_fingers,
    .joints = xr_openxr_joints,
    .delta = xr_openxr_delta,
    .should_render = xr_openxr_should_render,
    .eye_begin = xr_openxr_eye_begin,
    .eye_end = xr_openxr_eye_end,
    .frame_end = xr_openxr_frame_end,
    .flip_y = xr_graphics_flip_y,
    .eyes_alone = xr_graphics_eyes_alone,
};
