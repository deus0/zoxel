// The XR simulator: a headset on the desktop, both eyes side by side in the window (--xr-sim), an xr_runtime
//  (fun/runtime.c) as OpenXR's is
//  - turns zox_xr_active on, so it takes every branch a headset does (no player or ui cameras, the xr camera)
//  - the same per eye render (fun/eye_render.c) and free roam (fun/roam.c) as a headset, so what's right here
//      is right there, bar OpenXR itself (doc/plans/xr.md)
//  - the head: Q E turn it, R F tilt it; the sticks: W A S D the left (moves), arrows the right (turns)
//  - the buttons: space or enter A, backspace B, escape menu; the hands held ahead of the head, either side
//  - the keyboard and mouse feed the controllers (DeviceFeeder), they're not a device mode of their own
//  - eyes 64mm apart, each with a headset-like fov, a little wider on its outer side
byte zox_xr_sim = 0;
#define xr_sim_eye_distance 0.064f
#define xr_sim_fov_up 0.8f              // radians, up and down
#define xr_sim_head_speed 1.5f          // radians a second
#define xr_sim_hand_side 0.2f           // metres, the hands from the head
#define xr_sim_hand_drop 0.3f
#define xr_sim_hand_ahead 0.4f

float3 xr_sim_script_head_position = { 0, 0, 0 };
float3 xr_sim_script_hands[2];          // the hands' places in the room (tests), while xr_sim_script_hands_on
byte xr_sim_script_hands_on = 0;
float3 xr_sim_script_aims[2];           // the hands' aims (tests), apart from their grips, while xr_sim_script_aims_on
float4 xr_sim_script_aim_rotations[2] = { { 0, 0, 0, 1 }, { 0, 0, 0, 1 } };
byte xr_sim_script_aims_on = 0;
byte xr_sim_script_lost = 0;              // the hands not tracked (tests: the head's ray, the fallback)

void process_arguments_xr(ecs* world, char* args[], int count) {
    for (int i = 1; i < count; i++) {
        if (!strcmp(args[i], "--multiview")) {
            zox_gpu_multiview_wanted = 1;   // both eyes in one pass, if the gpu can (doc/plans/multiview.md)
        } else if (!strcmp(args[i], "--no-multiview")) {
            zox_gpu_multiview_wanted = 0;
        } else if (!strcmp(args[i], "--xr-sim")) {
            zox_xr_sim = 1;
            zox_xr_active = 1;
            zox_huds3D = 1;
            xr_depth_defaults(world);
            // a window twice as wide as high, each eye square side by side (a square one squeezed each eye to a
            //  thin strip, i.e. bash bsh/tst.sh screenshot --xr-sim), unless one's set (--1080p)
            if (!window_size_override.x) {
                window_size_override = (int2) { 1440, 720 };
            }
            zox_log("[XR] simulator on");
        }
    }
}

// the eye's four angles (left, right, down, up) for an eye of this aspect, outer side wider as a headset's
float4 xr_sim_eye_fov(byte eye, float aspect) {
    const float up = tanf(xr_sim_fov_up);
    const float side = up * aspect;
    const float shift = side * 0.1f * (eye == 0 ? 1 : -1);  // the left eye sees more to its left
    return (float4) { -atanf(side + shift), atanf(side - shift), -xr_sim_fov_up, xr_sim_fov_up };
}

// the head in the room: its neck where the script has it (walking, crouching), the head turned about it as a
//  person's (looking down, the eyes go forward and lower: fun/body.c xr_neck_room)
static inline float3 xr_sim_head_place(float4 head_rotation) {
    return float3_sub(float3_add(xr_sim_script_head_position, float4_rotate_float3(head_rotation, xr_neck_to_eyes)), xr_neck_to_eyes);
}

// the eye in the head's space: the head turned, the eye to its side
float4x4 xr_sim_eye_matrix(byte eye, float4 head_rotation) {
    // the head's place in the room (walking in it, scripted) then the eye's side of it, as a headset's eyes are
    const float3 offset = { (eye == 0 ? -0.5f : 0.5f) * xr_sim_eye_distance, 0, 0 };
    return float4x4_transform(float3_add(xr_sim_head_place(head_rotation), float4_rotate_float3(head_rotation, offset)), head_rotation);
}

static inline float xr_sim_axis(ecs* world, byte negative, byte positive) {
    return (float) keyboard_key_down(world, local_keyboard, positive) -
        (float) keyboard_key_down(world, local_keyboard, negative);
}

static inline entity xr_sim_keyboard(ecs* world) {
    (void) world;
    return zox_valid(local_keyboard) ? local_keyboard : 0;
}

static inline float4 xr_sim_head_rotation() {
    return quaternion_from_euler(xr_script_head_euler);
}

// the frame: the head turned by its keys
static byte xr_sim_frame_begin(ecs* world, byte* running) {
    (void) running;
    // its eyes' images are the window's: read top down on vulkan, as a headset's are (gl's from the bottom); left 0
    //  on vulkan the eyes drew upside down (tst xr_sim_eyes, xr_multiview)
    xr_sim_runtime.flip_y = render_backend == zox_render_backend_vulkan;
    const entity keyboard = xr_sim_keyboard(world);
    if (!keyboard) {
        return 0;
    }
    const float delta = (float) zox_delta_time;
    xr_script_head_euler.y += xr_sim_axis(world, zox_key_e, zox_key_q) * xr_sim_head_speed * delta;
    xr_script_head_euler.x += xr_sim_axis(world, zox_key_f, zox_key_r) * xr_sim_head_speed * delta;
    return 1;
}

// both eyes side by side in the window
static byte xr_sim_locate(ecs* world, float4* head_rotation, float3* head_position, xr_eye_view eyes[2]) {
    if (!zox_valid(main_app) || !zox_has(main_app, WindowSize)) {
        return 0;
    }
    *head_rotation = xr_sim_head_rotation();
    *head_position = xr_sim_head_place(*head_rotation);
    const int2 window = zox_getv(main_app, WindowSize);
    const float2 half = { window.x / 2, window.y };
    for (byte i = 0; i < 2; i++) {
        eyes[i] = (xr_eye_view) {
            .matrix = xr_sim_eye_matrix(i, *head_rotation),
            .fov = xr_sim_eye_fov(i, half.x / half.y),
            .viewport_position = { zox_gpu_multiview ? 0 : i * half.x, 0 },    // multiview: each its own target
            .viewport_size = half,
        };
    }
    return 1;
}

static byte xr_sim_inputs(ecs* world) {
    return xr_sim_keyboard(world) != 0;
}

static float2 xr_sim_stick(ecs* world, byte hand) {
    if (hand == xr_hand_left) {
        return float2_add(xr_script_stick(hand), (float2) { xr_sim_axis(world, zox_key_a, zox_key_d), xr_sim_axis(world, zox_key_s, zox_key_w) });
    }
    return float2_add(xr_script_stick(hand), (float2) { xr_sim_axis(world, zox_key_left, zox_key_right), xr_sim_axis(world, zox_key_down, zox_key_up) });
}

// whether the simulator holds a hand's button, from its key (the right hand's A, the left's menu)
static byte xr_sim_button(ecs* world, byte hand, byte type) {
    (void) hand;
    const entity keyboard = xr_sim_keyboard(world);
    switch (type) {
        case zox_btn_a: return keyboard_key_down(world, keyboard, zox_key_space) || keyboard_key_down(world, keyboard, zox_key_enter) || xr_script_button(type);
        case zox_btn_b: return keyboard_key_down(world, keyboard, zox_key_backspace) || xr_script_button(type);
        case zox_btn_start: return keyboard_key_down(world, keyboard, zox_key_escape) || xr_script_button(type);
        case zox_btn_y: return keyboard_key_down(world, keyboard, zox_key_r) || xr_script_button(type);
        default: return xr_script_button(type);
    }
}

static float4 xr_sim_fingers(ecs* world, byte hand) {
    const byte left = hand == xr_hand_left;
    return xr_fingers_from_buttons(
        xr_sim_button(world, hand, left ? zox_btn_y : zox_btn_a) || xr_sim_button(world, hand, left ? zox_btn_x : zox_btn_b),
        xr_sim_button(world, hand, left ? zox_btn_lt : zox_btn_rt),
        xr_sim_button(world, hand, left ? zox_btn_lb : zox_btn_rb));
}

// a hand held ahead of the head, to its side (or where a test puts it), its fingers ahead
static void xr_sim_hand_pose(byte hand, float3* position, float4* rotation) {
    const byte left = hand == xr_hand_left;
    if (xr_sim_script_hands_on) {
        *position = xr_sim_script_hands[left ? 0 : 1];
        *rotation = quaternion_identity;
        return;
    }
    const float4 head_rotation = xr_sim_head_rotation();
    const float3 offset = { left ? -xr_sim_hand_side : xr_sim_hand_side, -xr_sim_hand_drop, -xr_sim_hand_ahead };
    *position = float4_rotate_float3(head_rotation, offset);
    *rotation = head_rotation;
}

// a hand's grip, as OpenXR's: the controller held in it
static byte xr_sim_hand(ecs* world, byte hand, float3* position, float4* rotation) {
    (void) world;
    if (xr_sim_script_lost) {
        return 0;
    }
    if (xr_script_grip(hand, position, rotation)) {
        return 1;
    }
    xr_sim_hand_pose(hand, position, rotation);
    *rotation = xr_hand_to_grip(*rotation);
    return 1;
}

// where a hand points: its grip's pose, unless a test puts it apart (a headset's aim is ahead of the grip, tilted)
static byte xr_sim_aim(ecs* world, byte hand, float3* position, float4* rotation) {
    (void) world;
    if (xr_sim_script_lost) {
        return 0;
    }
    if (xr_script_point(hand, position, rotation)) {
        return 1;
    }
    if (xr_sim_script_aims_on) {
        *position = xr_sim_script_aims[hand ? 1 : 0];
        *rotation = xr_sim_script_aim_rotations[hand ? 1 : 0];
        return 1;
    }
    xr_sim_hand_pose(hand, position, rotation);
    return 1;
}

// a hand's joints while the hands are virtual (the pipe's mode hands), posed at its grip from its fingers' curls
static byte xr_sim_joints(ecs* world, byte hand, xr_hand_joints* joints) {
    float3 position;
    float4 rotation;
    return xr_script_hands && xr_sim_hand(world, hand, &position, &rotation) &&
        xr_hand_joints_scripted(world, hand, position, rotation, joints);
}

static float xr_sim_delta(ecs* world) {
    (void) world;
    return (float) zox_delta_time;
}

static byte xr_sim_should_render(ecs* world) {
    (void) world;
    return rendering;
}

#ifdef zox_multiview_gl
// multiview (--multiview, doc/plans/multiview.md): both eyes drawn into a 2 layer target of an eye's size, each layer
//  then copied to its half of the window; drawing each eye alone (xr_views_per_eye) its layer 0 to its half
static zox_gpu_views xr_sim_views;
static GLuint xr_sim_views_color = 0;

static int2 xr_sim_eye_size(ecs* world) {
    const int2 window = zox_valid(main_app) && zox_has(main_app, WindowSize) ? zox_getv(main_app, WindowSize) : int2_zero;
    return (int2) { window.x / 2, window.y };
}

static byte xr_sim_eye_begin(ecs* world, byte eye) {
    (void) eye;
    if (!zox_gpu_multiview) {
        return 1;
    }
    const int2 size = xr_sim_eye_size(world);
    if (!int2_equals(xr_sim_views.size, size)) {
        if (xr_sim_views_color) {
            glDeleteTextures(1, &xr_sim_views_color);
        }
        zox_gpu_views_create(&xr_sim_views, size);
        xr_sim_views_color = zox_gpu_views_color(size);
    }
    zox_gpu_views_bind(&xr_sim_views, xr_sim_views_color);
    return 1;
}

static void xr_sim_eye_end(ecs* world, byte eye) {
    if (!zox_gpu_multiview) {
        return;
    }
    zox_gpu_views_end();
    const int2 size = xr_sim_eye_size(world);
    for (byte i = 0; i < 2; i++) {
        if (eye == xr_eyes_both || eye == i) {
            zox_gpu_views_blit(&xr_sim_views, eye == xr_eyes_both ? i : 0, (int2) { i * size.x, 0 });
        }
    }
}
#elif defined(zox_vulkan)
// multiview on vulkan: as gl's, its 2 layer target and copies (graphics/vulkan/fun/views.c)
static int2 xr_sim_eye_size(ecs* world) {
    const int2 window = zox_valid(main_app) && zox_has(main_app, WindowSize) ? zox_getv(main_app, WindowSize) : int2_zero;
    return (int2) { window.x / 2, window.y };
}

static byte xr_sim_eye_begin(ecs* world, byte eye) {
    (void) eye;
    if (zox_gpu_multiview) {
        vulkan_bind_external_target(vulkan_sim_views(xr_sim_eye_size(world)));
    }
    return 1;
}

static void xr_sim_eye_end(ecs* world, byte eye) {
    if (!zox_gpu_multiview) {
        return;
    }
    vulkan_external_submit();
    const int2 size = xr_sim_eye_size(world);
    for (byte i = 0; i < 2; i++) {
        if (eye == xr_eyes_both || eye == i) {
            vulkan_sim_views_copy(eye == xr_eyes_both ? i : 0, (int2) { i * size.x, 0 });
        }
    }
}
#else
static byte xr_sim_eye_begin(ecs* world, byte eye) {
    (void) world;
    (void) eye;
    return 1;
}

static void xr_sim_eye_end(ecs* world, byte eye) {
    (void) world;
    (void) eye;
}
#endif

static void xr_sim_frame_end(ecs* world) {
    (void) world;
}

xr_runtime xr_sim_runtime = {   // flip_y set as its frame begins (xr_sim_frame_begin)
    .name = "simulator",
    .frame_begin = xr_sim_frame_begin,
    .locate = xr_sim_locate,
    .inputs = xr_sim_inputs,
    .stick = xr_sim_stick,
    .button = xr_sim_button,
    .aim = xr_sim_aim,
    .grip = xr_sim_hand,
    .fingers = xr_sim_fingers,
    .joints = xr_sim_joints,
    .delta = xr_sim_delta,
    .should_render = xr_sim_should_render,
    .eye_begin = xr_sim_eye_begin,
    .eye_end = xr_sim_eye_end,
    .frame_end = xr_sim_frame_end,
    .eyes_alone = 1,
};

// XR plays by its controllers: the keyboard, mouse and touchscreen never switch the device mode (DeviceFeeder), on
//  the simulator they feed the controllers, on a headset they're stray (Android's pointer and touch events flipped
//  the mode off the gamepad, Disabled the controllers: in game the stick didn't walk, start didn't pause, while
//  the menus, reading the sticks direct, still worked)
void xr_feed_devices(ecs* world, entity app) {
    (void) app;
    if (!zox_xr_active) {
        return;
    }
    const entity devices[] = { local_keyboard, local_mouse, local_touchscreen };
    for (int i = 0; i < 3; i++) {
        if (zox_valid(devices[i])) {
            zox_add(devices[i], DeviceFeeder);
        }
    }
}
