// XR hands: the player's arms reach for their controllers, with ik (bones/ik), so the body's hands are the
//  player's own
//  - each controller's tracked pose (this frame's, zoxp_inputs_extract), on the body where it is after physics
//    (zoxp_follow, xr_body_frame_get), is its shoulder's IKTarget, full weight, written in place so the solve
//    (zoxp_locals) reads it the same frame: the hand stays on the controller as the body walks
//  - the hand turns as the controller does (IKTargetRotation), the body's hand matches the real one
//  - the character is as tall as the player, its arms as long (xr_hands_height)
//  - its fingers curl as the player's (XrFingers, or the script's: the control pipe's fingers), hand_bone_curl
//  - a hand that can't reach shows a ghost at the controller (fun/ghost.c)
//  - an untracked hand (xr_hand_tracked 0) hangs at the body's side (xr_hands_rest)
//  - the shoulders are held (IKHeld): a punch leaves them be, the real hand punches
//  - the right shoulder is on -x (parts/sys/bones.c)
//  - waits on a player body (doc/plans/xr.md step 5): without a character's skeleton it does nothing
static entity xr_hands_shoulder(ecs* world, entity skeleton, byte hand) {
    const BoneLinks* bones = zox_valid(skeleton) ? zox_get(skeleton, BoneLinks) : NULL;   // none before the body's built
    if (!bones) {
        return 0;
    }
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone) || !zox_has(bone, ShoulderBone) || !zox_has(bone, IKWeight)) {
            continue;
        }
        const byte right = zox_getv(bone, LocalPosition3D).x < 0;
        if (right == (hand == xr_hand_right)) {
            return bone;
        }
    }
    return 0;
}

// the player's arm, shoulder to grip, as a 1.7m player's, scaled by their height (measured): an average person's until
//  calibrated (doc/design/vr.md), the body's arms built to it (ArmLength, parts' combine)
#define xr_player_arm 0.6f

// the hand's target, the controller's grip: the palm's middle on it; the arms the wearer's length, the body's shoulder
//  off theirs is what the ik's shoulder takes (arm_ik's reach past the arm: a hand held ahead fell short from their
//  shoulder, the body's eyes ahead of its shoulders, tst xr_hand_point)
//  - the grip on the body: the view's lead on it walking (xr_stick_lead_now) taken off, the hands stay with the body
static float3 xr_hands_grip(ecs* world, byte hand, xr_body_frame frame) {
    frame.position = float3_sub(frame.position, xr_stick_lead_now(world, xr_body_character(world)));
    return xr_body_frame_point(frame, xr_hand_tracked_position[hand]);
}

static float3 xr_hands_target(ecs* world, entity shoulder, float3 grip) {
    ik_arm arm;
    if (!ik_arm_find(world, shoulder, &arm)) {
        return grip;
    }
    const entity hand_bone = arm.bones[arm.length - 1];
    const float3 palm = float4_rotate_float3(zox_getv(hand_bone, Rotation3D), float3_scale(
        float3_sub(zox_getv(hand_bone, BoneCentre), zox_getv(hand_bone, BonePosition)), zox_getv(shoulder, Scale1)));
    return float3_sub(grip, palm);
}

// a hand's finger curls, 0 open to 1 closed (5, the thumb first): the script's, else its controller's (XrFingers, the
//  pinky the ring's)
static void xr_hands_curls(ecs* world, byte hand, float* curls) {
    if (xr_script_fingers_on[hand]) {
        memcpy(curls, xr_script_fingers[hand], sizeof(float) * 5);
        return;
    }
    const entity device = xr_controllers[hand];
    const float4 f = zox_valid(device) && zox_has(device, XrFingers) ? zox_getv(device, XrFingers) : float4_zero;
    const float from[5] = { f.x, f.y, f.z, f.w, f.w };
    memcpy(curls, from, sizeof(from));
}

// the player's character as tall as they are (measured from the floor) and its arms as long: set once its
//  body's built, the body built again to them (parts' combine, its HeightFloat and ArmLength)
static void xr_hands_height(ecs* world, entity character) {
    const float arm = xr_player_arm * xr_player_height / 1.7f;
    if (zox_getv(character, BodyDirty) != zox_generate_body_end ||
        (zox_has(character, HeightFloat) && zox_getv(character, HeightFloat) == xr_player_height &&
        zox_has(character, ArmLength) && zox_getv(character, ArmLength) == arm)) {
        return;
    }
    zox_setv(character, HeightFloat, xr_player_height);
    zox_setv(character, ArmLength, arm);
    zox_setv(character, BodyDirty, zox_generate_body_start);
}

// the body's hand to the grip, turned and curled as tracked: its hand bone, 0 without one (an arm removed)
static entity xr_hands_reach(ecs* world, entity skeleton, byte hand, float3 grip, float4 rotation, const float* curls) {
    const entity shoulder = xr_hands_shoulder(world, skeleton, hand);
    if (!zox_valid(shoulder)) {
        return 0;
    }
    if (!zox_has(shoulder, IKHeld)) {
        zox_add(shoulder, IKHeld);
        zox_setv(shoulder, IKTargetRotation, rotation);
    } else {
        zox_getm(shoulder, IKTargetRotation)->value = rotation;
    }
    zox_getm(shoulder, IKTarget)->value = xr_hands_target(world, shoulder, grip);
    zox_getm(shoulder, IKWeight)->value = 1;
    ik_arm arm;
    if (!ik_arm_find(world, shoulder, &arm) || !zox_has(arm.bones[arm.length - 1], HandBone)) {
        return 0;
    }
    hand_bone_curl(world, arm.bones[arm.length - 1], curls);
    return arm.bones[arm.length - 1];
}

// an untracked hand's arm (a controller asleep, lost) let go: weight 0, it hangs at the body's side as it walks
//  (arm_ik eases it back), not held where the controller was last seen, stretched after it as the body moves
static void xr_hands_rest(ecs* world, entity skeleton, byte hand) {
    const entity shoulder = xr_hands_shoulder(world, skeleton, hand);
    if (zox_valid(shoulder)) {
        zox_getm(shoulder, IKWeight)->value = 0;
    }
}

// a hand's grip in the world, as its body's hand takes it
byte xr_hands_grip_world(ecs* world, byte hand, float3* position, float4* rotation) {
    xr_body_frame frame;
    if (!xr_hand_tracked[hand] ||
        !xr_body_frame_get(world, xr_camera, xr_head_now_rotation, xr_head_now_position, &frame)) {
        return 0;
    }
    *position = xr_hands_grip(world, hand, frame);
    *rotation = quaternion_rotate(frame.rotation, xr_hand_tracked_rotation[hand]);
    return 1;
}

// the player's body's hand bone, 0 without one (an arm removed)
entity xr_hands_bone(ecs* world, byte hand) {
    const entity shoulder = xr_hands_shoulder(world, get_skeleton(world, xr_body_character(world)), hand);
    ik_arm arm;
    return zox_valid(shoulder) && ik_arm_find(world, shoulder, &arm) ? arm.bones[arm.length - 1] : 0;
}

// a finger's last segment (its bones down a finger, FingerBone, ByteValue its finger: 0 the thumb to 4 the pinky)
static entity xr_finger_bone(ecs* world, entity bone, byte finger, byte last) {
    iter it = zox_children(world, bone);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity e = it.entities[j];
            if (zox_has(e, FingerBone) && zox_getv(e, ByteValue) % 5 == finger) {
                zox_children_end(it);
                const entity next = last ? xr_finger_bone(world, e, finger, last) : 0;
                return next ? next : e;
            }
        }
    }
    return 0;
}

// a body's hand as built and posed, from its bones: its fingers' way (the wrist to the middle finger's last segment)
//  and its palm's facing (across the knuckles, the pinky's to the index's, with the fingers; the left a mirror)
byte xr_hand_axes(ecs* world, entity hand_bone, byte right, float3* fingers, float3* palm) {
    const entity index = xr_finger_bone(world, hand_bone, 1, 0), pinky = xr_finger_bone(world, hand_bone, 4, 0);
    const entity tip = xr_finger_bone(world, hand_bone, 2, 1);
    if (!index || !pinky || !tip) {
        return 0;
    }
    *fingers = float3_normalize(float3_sub(zox_getv(tip, Position3D), zox_getv(hand_bone, Position3D)));
    const float3 across = float3_normalize(float3_sub(zox_getv(index, Position3D), zox_getv(pinky, Position3D)));
    *palm = float3_normalize(right ? float3_cross(across, *fingers) : float3_cross(*fingers, across));
    return 1;
}

// multi threaded, the xr camera its one entity (one worker runs it): it writes only the shoulders' ik targets and
//  weights, read after the barrier by arm_ik_system (zoxp_locals); it reads the spine's lean and shift (written in
//  zoxp_update) and the bones' world transforms (the hierarchy's, later): none written in zoxp_follow
void xr_hands_ik_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (!it->count) {
        return;
    }
    const entity player = zox_players[0];
    if (!zox_xr_active || !zox_valid(player)) {
        return;
    }
    const entity character = zox_get_link(world, player, CharacterLink);
    if (zox_valid(character) && zox_has(character, BodyDirty)) {
        xr_hands_height(world, character);
    }
    const entity skeleton = get_skeleton(world, character);
    xr_body_frame frame;
    if (!zox_valid(skeleton) || !xr_body_frame_get(world, xr_camera, xr_head_now_rotation, xr_head_now_position, &frame)) {
        return;
    }
    for (byte hand = 0; hand < 2; hand++) {
        if (!xr_hand_tracked[hand]) {
            xr_hands_rest(world, skeleton, hand);
            xr_ghost_hide(world, hand);
            continue;
        }
        const float4 rotation = quaternion_rotate(quaternion_rotate(frame.rotation, xr_hand_tracked_rotation[hand]),
            xr_grip_to_hand());
        const float3 grip = xr_hands_grip(world, hand, frame);
        float curls[5];
        xr_hands_curls(world, hand, curls);
        xr_ghost_hand(world, hand, character, skeleton, xr_hands_reach(world, skeleton, hand, grip, rotation, curls), grip,
            rotation, curls);
    }
    zox_sys_on_end();
} zoxd_system(xr_hands_ik_system);

void zox_systems_xr_hands(ecs* world) {
    // after physics moved the body, before the arms' ik (zoxp_locals)
    zox_system(xr_hands_ik_system, zoxp_follow, [none] cameras.XrCamera);
    zox_set_enabled_id(ecs_id(xr_hands_ik_system), 0);
}

// the xr systems run only with a headset (or the simulator): zox_xr_active is set by now (arguments, tests' setup)
void xr_systems_boot(ecs* world, entity app) {
    (void) app;
    if (!zox_xr_active) {
        return;
    }
    zox_set_enabled_id(ecs_id(xr_room_walk_system), 1);
    zox_set_enabled_id(ecs_id(xr_head_bone_system), 1);
    zox_enable(zox_id(xr_head_sync_system));
    zox_set_enabled_id(ecs_id(xr_ghost_body_system), 1);
    zox_set_enabled_id(ecs_id(xr_hands_ik_system), 1);
    xr_ghosts_spawn(world);
}
