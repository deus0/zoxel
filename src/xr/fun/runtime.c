// The XR runtime: what a headset gives the engine, the same for OpenXR (openxr/runtime.c) and the simulator (sim/),
//  so the frame, the controllers and the eyes run through one set of systems (doc/plans/xr.md step 1)
//  - xr_frame_begin_system (zoxp_begin): the frame begun (a headset waits for its pace), the head located for the
//      frame's body, the culling set from the eyes
//  - xr_controllers_system (zoxp_inputs_extract): each hand's stick, buttons and poses into its controller device
//      - aim: where the hand points (the device's pose: rays at 3D ui)
//      - grip: where the hand holds the controller (the body's hands reach it: fun/hands.c)
//      - joints: a tracked hand's (hand tracking), its debug hand with no body (fun/gizmo.c)
//  - xr_render_system (zoxp_render): the head and eyes located again (the freshest), free roam, each eye drawn
//      (fun/eye_render.c), the frame ended
//  - the backend: a headset's (xr_runtime_now, set at boot with zox_xr), else the simulator's while zox_xr_sim is on
//      (--xr-sim, or a test's setup); neither, nothing runs
//  - poses are in the tracking space (the room), a hand's or eye's

typedef struct {
    const char* name;
    // the frame's start: returns whether a frame began (a headset's paced by xrWaitFrame); running cleared when
    //  the runtime's done (the session's over)
    byte (*frame_begin)(ecs* world, byte* running);
    // the head (between the eyes) and both eyes, located now; returns whether they were
    byte (*locate)(ecs* world, float4* head_rotation, float3* head_position, xr_eye_view eyes[2]);
    // the inputs, read once a frame before the hands: returns whether they can be
    byte (*inputs)(ecs* world);
    float2 (*stick)(ecs* world, byte hand);         // as OpenXR has it (x right, y up)
    byte (*button)(ecs* world, byte hand, byte type);
    byte (*aim)(ecs* world, byte hand, float3* position, float4* rotation);    // returns whether it's tracked
    byte (*grip)(ecs* world, byte hand, float3* position, float4* rotation);
    float4 (*fingers)(ecs* world, byte hand);       // curled, 0 to 1: thumb, index, middle, ring and pinky (XrFingers)
    byte (*joints)(ecs* world, byte hand, xr_hand_joints* joints);    // a hand's (hand tracking), whether it's tracked
    float (*delta)(ecs* world);                     // the frame's time step, the roam's
    byte (*should_render)(ecs* world);
    byte (*eye_begin)(ecs* world, byte eye);        // binds the eye's image (xr_eyes_both: both, multiview), returns whether it can draw
    void (*eye_end)(ecs* world, byte eye);
    void (*frame_end)(ecs* world);
    byte flip_y;                                    // its images read top down (a headset's swapchains)
    byte eyes_alone;    // multiview on, an eye can still be drawn alone (xr_views_per_eye): not a gl headset's (its
                        //  programs draw 2 views, the eyes one image, so an eye's layer can't be drawn alone)
} xr_runtime;

byte xr_views_per_eye = 0;  // multiview on, each eye drawn alone anyway (tst xr_multiview's reference)
const xr_runtime* xr_runtime_now = NULL;
static byte xr_runtime_frame_open = 0;
extern byte zox_xr_sim;
extern xr_runtime xr_sim_runtime;

static inline const xr_runtime* xr_runtime_get() {
    return xr_runtime_now ? xr_runtime_now : (zox_xr_sim ? &xr_sim_runtime : NULL);
}

void xr_frame_begin_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const xr_runtime* runtime = xr_runtime_get();
    if (!runtime) {
        return;
    }
    byte running = 1;
    xr_runtime_frame_open = runtime->frame_begin(world, &running);
    if (xr_runtime_frame_open) {
        // the head for this frame's body (the head bone, the hands' shoulders), located again before the eyes draw
        float4 rotation;
        float3 position;
        xr_eye_view eyes[2];
        if (runtime->locate(world, &rotation, &position, eyes)) {
            xr_head_now_rotation = rotation;
            xr_head_now_position = position;
            xr_cull_set(world, eyes[0].fov, eyes[1].fov);
            if (zox_valid(xr_camera)) {
                zox_setv(xr_camera, PixelSize, float2_to_int2(eyes[0].viewport_size));  // an eye's: a portal's view as sharp
            }
        }
    }
    if (!running) {
        zox_log("[XR] the runtime [%s] ended, ending the game", runtime->name);
        engine_end();
    }
    zox_sys_on_end();
} zoxd_system(xr_frame_begin_system);

// each hand into its controller: its zevices (stick, buttons), its aim (the device's pose), its grip (the body's hand)
void xr_controllers_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const xr_runtime* runtime = xr_runtime_get();
    if (!runtime || !runtime->inputs(world)) {
        return;
    }
    zox_sys_begin();
    zox_sys_in(XrHand);
    zox_sys_out(DeviceHasInput);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(XrHand, hand_);
        zox_sys_o(DeviceHasInput, has_input);
        const byte hand = hand_->value == xr_hand_right ? xr_hand_right : xr_hand_left;
        const float2 stick = runtime->stick(world, hand);
        byte any = stick.x != 0 || stick.y != 0;
        iter it2 = zox_children(world, e);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                const entity e2 = it2.entities[j];
                if (zox_has(e2, ZeviceStick)) {
                    xr_controller_stick_set(world, e2, stick);
                } else if (zox_has(e2, ZeviceButton)) {
                    const byte held = runtime->button(world, hand, zox_getv(e2, DeviceButtonType));
                    xr_controller_button(world, e2, held);
                    any |= held;
                } else if (zox_has(e2, ZevicePointer)) {
                    xr_controller_ray_click(world, e2, runtime->button(world, hand, hand == xr_hand_right ? zox_btn_rt : zox_btn_lt));
                }
            }
        }
        has_input->value = any;
        zox_setv(e, XrFingers, runtime->fingers(world, hand));
        float3 position;
        float4 rotation;
        if (runtime->grip(world, hand, &position, &rotation)) {
            xr_hand_track(hand, position, rotation);
        }
        const byte tracked = runtime->aim(world, hand, &position, &rotation);
        if (tracked) {
            xr_controller_pose(world, e, position, rotation);
        }
        xr_hand_raycast(world, e, hand, tracked);
        xr_hand_joints joints;
        xr_gizmo_update(world, hand, runtime->joints(world, hand, &joints) ? &joints : NULL);
    }
    xr_hand_rays_sync(world);
    // both sticks pressed (L3 R3) toggle the navigator
    static byte sticks_pressed = 0;
    const byte sticks = runtime->button(world, xr_hand_left, zox_btn_left_stick_push) && runtime->button(world, xr_hand_right, zox_btn_right_stick_push);
    if (sticks && !sticks_pressed) {
        xr_navigator_set(world, !xr_navigating);
    }
    sticks_pressed = sticks;
    zox_sys_on_end();
} zoxd_system(xr_controllers_system);

// both eyes into the one image (multiview), through their targets or straight
// drawn straight into the frame's images (post processing off): flipped as the eye pass flips its target on vulkan
//  (fun/eye_target.c), its frame images aren't flipped as its render textures are (vulkan/fun/state.c)
static inline byte xr_direct_flip_y(const xr_runtime* runtime) {
    return runtime->flip_y != (render_backend == zox_render_backend_vulkan);
}

// - per_eye: multiview's reference (xr_views_per_eye), each eye drawn alone into its target
static void xr_render_both(ecs* world, const xr_runtime* runtime, const xr_eye_view eyes[2], float4x4 body, byte targets,
    byte per_eye)
{
    if (targets && per_eye) {
        for (byte i = 0; i < 2; i++) {
            xr_eye_target_draw(world, i, eyes, body);
        }
    } else if (targets) {
        xr_eye_targets_draw(world, eyes, body);
    }
    if (!runtime->eye_begin(world, xr_eyes_both)) {
        return;
    }
    if (targets) {
#ifdef zox_multiview_offscreen
        // both eyes' post processing in one multiview pass, each eye's layer into its own
        xr_eye_views_pass(world, eyes, runtime->flip_y, per_eye);
#else
        for (byte i = 0; i < 2; i++) {
            zox_gpu_views_layer(i);
            xr_eye_target_pass(world, i, &eyes[i], runtime->flip_y);
        }
        zox_gpu_views_layer(2);
#endif
    } else {
        xr_render_views(world, eyes, body, xr_direct_flip_y(runtime));
    }
    runtime->eye_end(world, xr_eyes_both);
}

// an eye alone, through its target or straight
static void xr_render_one(ecs* world, const xr_runtime* runtime, byte i, const xr_eye_view eyes[2], float4x4 body, byte targets) {
    const xr_eye_view* eye = &eyes[i];
    if (targets) {
        xr_eye_target_draw(world, i, eyes, body);
    }
    if (!runtime->eye_begin(world, i)) {
        return;
    }
    if (targets) {
        xr_eye_target_pass(world, i, eye, runtime->flip_y);
    } else {
        xr_render_eye(world, i, eye, body, eye->viewport_position, eye->viewport_size, xr_direct_flip_y(runtime));
    }
    runtime->eye_end(world, i);
}

void xr_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    const xr_runtime* runtime = xr_runtime_get();
    if (!runtime || !xr_runtime_frame_open) {
        return;
    }
    xr_runtime_frame_open = 0;
    const float delta = runtime->delta(world);
    float4 head_rotation;
    float3 head_position;
    xr_eye_view eyes[2];
    if (!runtime->locate(world, &head_rotation, &head_position, eyes)) {
        runtime->frame_end(world);
        return;
    }
    // the sticks drive the menus while one's open (fun/controller.c)
    const byte roaming = xr_roam_input_enabled(world);
    const float2 move = roaming ? xr_controller_stick(world, xr_hand_left) : float2_zero;
    const float2 turn = roaming ? xr_controller_stick(world, xr_hand_right) : float2_zero;
    xr_roam_update(world, xr_camera, move, turn, head_rotation, head_position, delta);
    if (runtime->should_render(world)) {
        const float4x4 body = xr_view_body;
        xr_early_draw(world, query, eyes, body);
        // the eyes' targets while outlines, bloom, a tonemap or hdr is on (fun/eye_target.c): drawn into first, each
        //  eye's image then given its pass
        //  - multiview: both eyes in one pass (doc/plans/multiview.md); its reference (xr_views_per_eye) each eye
        //    alone, into its layer (the runtime's eyes_alone), else into its target (made for it)
        const byte per_eye = zox_gpu_multiview && xr_views_per_eye;
        const byte targets = xr_eye_targets_update(world, eyes, per_eye && !runtime->eyes_alone);
        const byte both = zox_gpu_multiview && (targets || !per_eye);
        if (both) {
            xr_render_both(world, runtime, eyes, body, targets, per_eye);
        }
        for (byte i = 0; i < 2 && !both; i++) {
            xr_render_one(world, runtime, i, eyes, body, targets);
        }
    }
    runtime->frame_end(world);
    zox_sys_on_end();
} zoxd_system(xr_render_system);

void zox_systems_xr_runtime(ecs* world) {
    // first, so the inputs (zoxp_inputs_extract) read the controllers at the frame's display time
    zox_system_1(xr_frame_begin_system, zoxp_begin, 0);
    // zoxp_begin, before every reader: the main thread ones in zoxp_spawn (navigator_shift_system, huds before xr)
    zox_system_1(
        xr_controllers_system,
        zoxp_begin,
        [in] xr.XrHand,
        [out] inputs.DeviceHasInput,
        [none] xr.XrController
    );
    zox_filter(
        xr_early_cameras,
        [in] cameras.CameraCarry,
        [in] core.PixelSize,
        [in] render_cameras.FrameBufferLink,
        [none] cameras.CameraEarly,
        [none] !cameras.CameraIdle
    );
    zox_system_ctx_1(xr_render_system, zoxp_render, xr_early_cameras, 0);
}
