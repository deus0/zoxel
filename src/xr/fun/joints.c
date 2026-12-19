// a tracked hand's joints (hand tracking: XR_EXT_hand_tracking), in the room (the tracking space) as a grip is
//  - OpenXR's 26 in its order: the palm, the wrist, then each finger's from its base to its tip (the thumb's 4: its
//    metacarpal, proximal, distal and tip; the others' 5: metacarpal, proximal, intermediate, distal and tip)
//  - a headset's from its hand tracker (openxr/runtime.c); the simulator's, and scripted hands', posed at the grip from
//    the fingers' curls (xr_hand_joints_curled)
//  - drawn as lines, a bone between each two (fun/gizmo.c), with no body
#define xr_joints 26                // XR_HAND_JOINT_COUNT_EXT, a hand's: fixed by OpenXR
#define xr_joint_palm 0
#define xr_joint_wrist 1
#define xr_joint_palm_length 0.055f     // shares of the wearer's height: the wrist to the knuckles
#define xr_joint_palm_breadth 0.047f    // the index's knuckle to the pinky's
typedef struct {
    float3 position[xr_joints];
} xr_hand_joints;

// a finger's first joint (its metacarpal's) and how many it has (0 the thumb to 4 the pinky)
static inline byte xr_joint_first(byte finger) {
    return finger ? 1 + finger * 5 : 2;
}

static inline byte xr_joint_count(byte finger) {
    return finger ? 5 : 4;
}

// a hand's joints posed from its fingers' curls (0 open to 1 closed, the thumb first), at its grip: in the hand's frame
//  (xr_grip_to_hand: the fingers along -z, the thumb up, the palm's middle at the grip), each finger's segments after
//  its knuckle bent toward the palm by its curl, sized by the wearer (shares of their height)
void xr_hand_joints_curled(byte hand, float3 grip_position, float4 grip_rotation, const float* curls, xr_hand_joints* joints) {
    const float4 rotation = quaternion_rotate(grip_rotation, xr_grip_to_hand());
    const float l = xr_joint_palm_length, b = xr_joint_palm_breadth;
    const float3 palm = { hand == xr_hand_right ? -1 : 1, 0, 0 };
    float3 local[xr_joints];
    local[xr_joint_palm] = float3_zero;
    local[xr_joint_wrist] = (float3) { 0, 0, l / 2 };
    const float lengths[5][3] = {
        { 0.020f, 0.016f, 0 },              // the thumb's: proximal, distal
        { 0.024f, 0.015f, 0.012f },         // the others': proximal, intermediate, distal
        { 0.026f, 0.017f, 0.013f },
        { 0.024f, 0.016f, 0.012f },
        { 0.019f, 0.012f, 0.011f },
    };
    for (byte f = 0; f < 5; f++) {
        const byte first = xr_joint_first(f);
        const byte segments = xr_joint_count(f) - 2;
        const float y = f ? b / 2 - (f - 1) * b / 3 : b / 2;
        local[first] = f ? (float3) { 0, y / 2, l / 3 } : (float3) { 0, b / 6, l / 3 };
        local[first + 1] = f ? (float3) { 0, y, -l / 2 } : (float3) { 0, y, l / 6 };
        const float3 along = f ? (float3) { 0, 0, -1 } : float3_normalize((float3) { 0, 1, -1 });
        const float bend = f ? (float) M_PI / 3 : (float) M_PI / 4;
        for (byte s = 0; s < segments; s++) {
            const float turn = curls[f] * (s + 1) * bend;
            const float3 way = float3_add(float3_scale(along, cosf(turn)), float3_scale(palm, sinf(turn)));
            local[first + 2 + s] = float3_add(local[first + 1 + s], float3_scale(way, lengths[f][s]));
        }
    }
    for (byte j = 0; j < xr_joints; j++) {
        joints->position[j] = float3_add(grip_position,
            float4_rotate_float3(rotation, float3_scale(local[j], xr_player_height)));
    }
}

// scripted hands' joints (the pipe's mode hands, tests): posed at the grip, curled as the hand's fingers are
byte xr_hand_joints_scripted(ecs* world, byte hand, float3 grip_position, float4 grip_rotation, xr_hand_joints* joints) {
    float curls[5];
    xr_hands_curls(world, hand, curls);
    xr_hand_joints_curled(hand, grip_position, grip_rotation, curls, joints);
    return 1;
}
