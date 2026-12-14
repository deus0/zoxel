// scripted XR inputs: the head, sticks, buttons and pointed hands set by tests and the control pipe
//  (src/debug/ins/control.c), read by both runtimes, the simulator's (sim/) and a headset's (openxr/runtime.c)
float3 xr_script_head_euler = { 0, 0, 0 };   // the head's turn (radians): the simulator's, a headset's while xr_script_head_on
byte xr_script_head_on = 0;                 // a headset's head turned by the script, not its tracking (the control pipe)
// on top of the keys or a headset's controllers: the sticks; buttons by a gamepad's types (zox_btn_a, zox_btn_start...):
//  the right hand's A and B, the left's Y and menu (start), the grips (lb, rb) and triggers (lt, rt)
byte xr_script_buttons[zox_btn_rt + 1];
float2 xr_sim_script_stick = { 0, 0 };
float2 xr_sim_script_left_stick = { 0, 0 };
// virtual hands, not controllers (the pipe's mode hands): as XR_EXT_hand_interaction gives them, an aim, a pinch (the
//  trigger) and a grasp (the grip), no sticks or face buttons: the script's others are dropped
byte xr_script_hands = 0;

// a hand's scripted stick and buttons (tests, playtests): both runtimes add them to their own, the simulator's keys
//  or a headset's controllers, so a script drives either
float2 xr_script_stick(byte hand) {
    if (xr_script_hands) {
        return float2_zero;
    }
    return hand == xr_hand_left ? xr_sim_script_left_stick : xr_sim_script_stick;
}

// a hand pointed by the script (the control pipe's aim and hand): placed off the head and turned from its facing (its
//  frame: metres, radians), its aim and grip both; a headset's in place of its tracked controller (pointing at menus
//  remotely: the menus open ahead of the head, wherever a headset on a desk faces in its room)
byte xr_script_point_on[2];
float3 xr_script_point_euler[2];
float3 xr_script_point_place[2] = { { -0.18f, -0.25f, -0.25f }, { 0.18f, -0.25f, -0.25f } };  // off the head, its frame

byte xr_script_point(byte hand, float3* position, float4* rotation) {
    hand = hand ? 1 : 0;
    if (!xr_script_point_on[hand]) {
        return 0;
    }
    *position = float3_add(xr_head_now_position, float4_rotate_float3(xr_head_now_rotation, xr_script_point_place[hand]));
    *rotation = quaternion_rotate(xr_head_now_rotation, quaternion_from_euler(xr_script_point_euler[hand]));
    return 1;
}

// a grip pose onto the hand's turn (arm_ik's target: fingers along -z, thumb up): OpenXR's grip runs -z along the
//  handle through the fist (pinky to thumb), its palm on x, so a hand's fingers lie along its -y (tst xr_hand_axes;
//  on a Quest the aim's ~20 degrees off the grip's -y)
static inline float4 xr_grip_to_hand() {
    return quaternion_from_axis_angle(float3_right, -(float) M_PI / 2);
}

// a hand's turn as a grip holding it would be (the simulator's and scripts' grips, a headset's)
static inline float4 xr_hand_to_grip(float4 rotation) {
    return quaternion_rotate(rotation, quaternion_inverse(xr_grip_to_hand()));
}

// a scripted point's grip: its hand held along it
byte xr_script_grip(byte hand, float3* position, float4* rotation) {
    if (!xr_script_point(hand, position, rotation)) {
        return 0;
    }
    *rotation = xr_hand_to_grip(*rotation);
    return 1;
}

// a hand's fingers curled by the script (the control pipe's fingers), 0 open to 1 closed: thumb, index, middle, ring and
//  pinky, in place of its controller's (XrFingers) on the body's hand (fun/hands.c)
byte xr_script_fingers_on[2];
float xr_script_fingers[2][5];

byte xr_script_button(byte type) {
    const byte hand_input = type == zox_btn_lt || type == zox_btn_rt || type == zox_btn_lb || type == zox_btn_rb;
    return type <= zox_btn_rt && xr_script_buttons[type] && (!xr_script_hands || hand_input);
}

// a hand's fingers as its buttons press them: the thumb on a face button, the index on the trigger, the rest on the grip
float4 xr_fingers_from_buttons(byte thumb, byte trigger, byte grip) {
    return (float4) { thumb, trigger, grip, grip };
}
