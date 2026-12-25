// The right arm in normal play, with ik: a guard while it's raised, a swing (a punch, a place, eating) as a motion
//  - a swing (SwingStart, SwingSpeed, SwingKind: bones/fun/swing.c) over its swing time, posed by its kind's entry in
//    swings (dat/swings.c): the hand back, then out to land at its hit, held, recovered to the guard; the body turns
//    with it (SpineTwist, sys/spine.c)
//  - raised (RaiseShoulder: actions/sys/guard.c) the hand rests at the guard: ahead where the head looks, a little up
//    and in, the elbow relaxed, not locked; a first person camera sees it (held low by the chest it was out of view)
//  - the weight eases on and off, so the arm never snaps; lowered and not swinging it returns to its swing, its guard
//    moving with the body till it's down
//  - the head's facing is +z, a first person camera on it faces -z
//  - the off hand (the left, OffShoulderBoneLink) in a punch: up at the guard too, out ahead as the right winds up,
//    pulled back to the chin as it lands (the recoil, swing_off), held up a moment after (swing_off_linger) so it
//    doesn't drop between punches
//  - a held shoulder (IKHeld, XR hands) is left be: the real hand moves it
//  - its palm held out at a point (PalmTarget, fun/palm.c): that over the guard, the upper body turned to it
//  - written in place, not deferred, so the solve (arm_ik.c) reads it this frame; after physics (zoxp_follow), from
//    where the body is now
#define ik_swing_raise_rate 6.0f    // how fast the weight eases on: 0.2 seconds, before a punch's hit
#define ik_swing_lower_rate 1.7f    // and off: 0.7 seconds
#define swing_off_linger 0.6        // seconds the off hand's guard stays up after its swing

// up or down (by) this frame: slow to leave and to settle, quickest halfway
static inline void swing_weight_ease(IKWeight* weight, float by) {
    const float w = weight->value;
    weight->value = fmaxf(0, fminf(1, w + by * (0.3f + 4 * w * (1 - w))));
}

// a shoulder's ik, if a swing can move it (not held by XR hands)
static inline IKWeight* swing_weight_of(ecs* world, entity shoulder) {
    return zox_valid(shoulder) && zox_has(shoulder, IKWeight) && !zox_has(shoulder, IKHeld) ?
        zox_getm(shoulder, IKWeight) : NULL;
}

// an arm's hand to a pose: from its shoulder at rest (as the body is now, not shrugged), along the look, in to the body's middle, up
//  - looking up, posed as looking level then turned up about the eyes, not the shoulder, and no further from the
//    shoulder than the pose is level (in along its line from the eyes): turned about the shoulder its up went back with the head's, the hand over and
//    behind the head, out of view, the arm locked straight (tst guard_pitch)
//  - its elbow's way (IKPole) written to pole too, if given
static inline byte swing_arm_target(ecs* world, const skeleton_now* now, entity shoulder, float4 head_rotation,
    float3 look, float flip, swing_pose pose, const palm_out* palm, float3 eye, float3* pole)
{
    ik_arm arm;
    if (!ik_arm_find(world, shoulder, &arm)) {
        return 0;
    }
    const float3 from = ik_shoulder_rest_point(world, now, zox_get_link(world, shoulder, SkeletonLink), shoulder);
    // the arm's length from its bones as the hierarchy left them, all last frame's: from the shoulder carried to
    //  now to an elbow not carried it read short by however far the body moved or turned since, the guard
    //  (a share of the reach) pulled in and out turning and walking (choppy, tst skeleton_guard_steady)
    const float3 elbow = zox_getv(arm.bones[arm.length - 2], Position3D);
    const float reach = float3_distance(zox_getv(shoulder, Position3D), elbow) +
        float3_distance(elbow, zox_getv(arm.bones[arm.length - 1], Position3D));
    // the right shoulder's on -x: in is +x
    const float side_sign = zox_getv(shoulder, LocalPosition3D).x < 0 ? 1 : -1;
    const float3 level = float3_normalize((float3) { look.x, 0, look.z });
    const byte looking_up = look.y > 0.001f && (look.x || look.z);
    const float4 lift = looking_up ? quaternion_from_to(level, look) : quaternion_identity;
    const float4 posed = looking_up ? quaternion_rotate(quaternion_inverse(lift), head_rotation) : head_rotation;
    const float3 side = float4_rotate_float3(posed, (float3) { side_sign * flip, 0, 0 });
    const float3 up = float4_rotate_float3(posed, float3_up);
    float3 target = float3_add(from, float3_scale(looking_up ? level : look, pose.out * reach));
    target = float3_add(target, float3_scale(side, pose.in * reach));
    target = float3_add(target, float3_scale(up, pose.up * reach));
    if (looking_up) {
        // turned up about the eyes, all the way: past the arm's reach the shoulder shrugs up to it (arm_ik.c), past
        //  that the hand along its line from the shoulder, the arm reaching into the sky (a 1.7m body's arm is only
        //  1.5 times its eyes' distance from its shoulder: held to 0.9 of it the block sat by the cheek, tst held_view;
        //  pulled in to the eyes instead it came so close it filled the view's centre looking at the sky; held back
        //  from the look the arm hung low, tst guard_pitch)
        target = float3_add(eye, float4_rotate_float3(lift, float3_sub(target, eye)));
        const float most = (0.9f + ik_shoulder_reach) * reach;
        const float3 d = float3_sub(target, from);
        const float length = float3_length(d);
        if (length > most) {
            target = float3_add(from, float3_scale(d, most / length));
        }
    }
    // its palm out at a point instead, by how far it's blended to that (fun/palm.c)
    const float3 out = palm ? palm_way(now, from, palm) : float3_zero;
    if (palm) {
        target = float3_lerp(target, float3_add(from, float3_scale(out, palm_reach * reach)), palm->blend);
    }
    zox_getm(shoulder, IKTarget)->value = target;
    // a fist's hand, a punch's or a place's: its fingers along the arm, its thumb up the view, the palm in (the right
    //  hand's left, ik_hand_rest_to_target), rolled by the pose: the thumb toward the body, the palm down (a punch's
    //  end); not turned as the forearm rolled (looking up its palm faced ahead, a hand up against the sun)
    const float3 view_up = float4_rotate_float3(head_rotation, float3_up);
    const float3 line = float3_sub(target, from);
    if (float3_length(line) > 0.0001f) {
        const float4 fist = ik_turn_to((float3) { 0, 0, -1 }, float3_up, float3_normalize(line), view_up);
        // the thumb rolled toward the body (the palm down), the right's toward the view's left
        const float4 roll = quaternion_from_axis_angle((float3) { 0, 0, 1 }, pose.roll * side_sign);
        // then tipped about its knuckles' line (a stab's point ahead)
        const float4 pitch = quaternion_from_axis_angle((float3) { 1, 0, 0 }, pose.pitch);
        const float4 turned = quaternion_rotate(quaternion_rotate(fist, roll), pitch);
        zox_set(shoulder, IKTargetRotation, { palm ? quaternion_normalize2(quaternion_slerp(turned, palm_rotation(out), palm->blend)) : turned });
    }
    // its elbow under the arm (down the view), a little out: it bent out to the side reaching up
    const float3 under = float3_add(float3_scale(view_up, -1), float3_scale(side, -0.3f));
    zox_set(shoulder, IKPole, { under });
    if (pole) {
        *pole = under;
    }
    return 1;
}

// a reach to a point on the body (zox_swing_draw with a SwingTarget: in its chest's rest space, a sword's grip on its
//  back), not a pose ahead: the hand's middle to it, the elbow up and out over the shoulder (bent below the hand the
//  forearm went through the head), eased from the guard by the swing's timing; follows the chest as it turns, and
//  the point's from the body's parts, so any arm's size reaches it (its shoulder shrugs past its reach, arm_ik.c)
static inline void swing_reach_body(ecs* world, const skeleton_now* now, entity skeleton, entity shoulder, float p,
    float3 pole)
{
    const swing_data* swing = &swings[zox_swing_draw];
    const float f = p < swing->back_end ? zox_ease_between(zox_ease_in_out, 0, swing->back_end, p) :
        p < swing->held_end ? 1 : 1 - zox_ease_between(zox_ease_in_out, swing->held_end, 1, p);
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    const entity chest = bones && bones->length ? bones->value[0] : 0;
    ik_arm arm;
    if (!zox_valid(chest) || !ik_arm_find(world, shoulder, &arm)) {
        return;
    }
    const float4 chest_rotation = skeleton_now_bone_rotation(world, now, skeleton, chest);
    const float3 grip = float3_add(skeleton_now_point(now, zox_getv(chest, Position3D)),
        float4_rotate_float3(chest_rotation, zox_getv(skeleton, SwingTarget)));
    // its wrist off the grip by the hand's middle (at rest in its own space), turned as it's held
    const entity hand = arm.bones[arm.length - 1];
    const byte right = zox_getv(shoulder, LocalPosition3D).x < 0;
    const float4 hand_world = quaternion_rotate(zox_getv(shoulder, IKTargetRotation), ik_hand_rest_to_target(right));
    const float3 middle = zox_has(hand, BoneCentre) ? float4_rotate_float3(hand_world,
        float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition))) : float3_zero;
    IKTarget* target = zox_getm(shoulder, IKTarget);
    target->value = float3_lerp(target->value, float3_sub(grip, middle), f);
    const float3 up_out = float4_rotate_float3(chest_rotation, (float3) { right ? -0.6f : 0.6f, 1, 0.2f });
    zox_set(shoulder, IKPole, { float3_lerp(pole, up_out, f) });
}

void swing_ik_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float delta = zox_delta_time < 0.1f ? zox_delta_time : 0.1f;
    const float lift_by = ik_swing_raise_rate * delta, lower_by = ik_swing_lower_rate * delta;
    zox_sys_begin();
    zox_sys_in(SwingStart);
    zox_sys_in(SwingSpeed);
    zox_sys_in(RaiseShoulder);
    zox_sys_in(SwingKind);
    zox_sys_out(SpineTwist);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SwingStart, start);
        zox_sys_i(SwingSpeed, speed);
        zox_sys_i(RaiseShoulder, raise);
        zox_sys_i(SwingKind, kind);
        zox_sys_o(SpineTwist, twist);
        IKWeight* weight = swing_weight_of(world, zox_get_link(world, e, ShoulderBoneLink));
        if (!weight) {
            continue;
        }
        const entity shoulder = zox_get_link(world, e, ShoulderBoneLink);
        const entity off_shoulder = zox_get_link(world, e, OffShoulderBoneLink);
        IKWeight* off_weight = swing_weight_of(world, off_shoulder);
        const double passed = zox_current_time - start->value;
        const byte known = start->value > 0 && speed->value > 0 && passed >= 0 && kind->value < zox_swing_kinds;
        const byte swinging = known && passed < speed->value;
        const byte off_active = off_weight && known && swings[kind->value].has_off && passed < speed->value + swing_off_linger;
        // the right arm holds its guard with the left's linger: both fists up after a punch
        const byte palm_held = zox_has(e, PalmBlend) && zox_getv(e, PalmHold) > 0;
        const byte active = swinging || raise->value || off_active || palm_held;
        palm_out palm = { float3_zero, 0, 0 };
        if (zox_has(e, PalmBlend)) {
            PalmBlend* blend = zox_getm(e, PalmBlend);
            if (palm_held) {
                zox_getm(e, PalmHold)->value -= (float) zox_delta_time;
            }
            // from its side straight out, not by the guard; let go it sinks from there as the arm lowers
            blend->value = palm_held && !weight->value ? 1 : clampf(blend->value + (palm_held ? lift_by : -lower_by), 0, 1);
            palm.blend = float_smoothstep(blend->value);
            palm.point = zox_getv(e, PalmTarget);
        }
        if (off_weight && !off_active) {
            swing_weight_ease(off_weight, -lower_by);
        }
        if (!active) {
            twist->value = 0;
            swing_weight_ease(weight, -lower_by);
            if (!weight->value && !(off_weight && off_weight->value)) {
                continue;
            }
        }
        entity head = zox_get_link(world, e, HeadBoneLink);
        if (!zox_valid(head)) {
            continue;
        }
        float3 facing = float3_forward;
        float flip = 1;     // a camera faces -z, its x the body's flipped
        // where the body is now (physics moved it after the hierarchy placed the bones), the head and camera
        //  turned as they are this frame (their local turns: the look, a mouse's pitch), not the hierarchy's
        //  last (a frame behind the view: the guard juddered in it turning, tst skeleton_guard_steady)
        const skeleton_now now = skeleton_now_get(world, e);
        const entity head_parent = zox_get_parent(world, head);
        float4 head_rotation = quaternion_rotate(
            skeleton_now_rotation(&now, zox_valid(head_parent) && zox_has(head_parent, Rotation3D) ?
                zox_getv(head_parent, Rotation3D) : zox_getv(head, Rotation3D)),
            zox_valid(head_parent) && zox_has(head_parent, Rotation3D) ? zox_getv(head, LocalRotation3D) : quaternion_identity);
        // a first person look: the camera's, or the one held while it roams (free roam: the pose stays)
        const entity camera = zox_get_child_by_id(world, head, zox_id(Camera));
        float4 first_person;
        const float4 head_world = head_rotation;
        if (first_person_look(world, e, head, &first_person)) {
            head_rotation = quaternion_rotate(head_rotation, first_person);
            facing = float3_backward;
            flip = -1;
        }
        const float3 look = float4_rotate_float3(head_rotation, facing);
        float3 eye = skeleton_now_point(&now, zox_getv(zox_valid(camera) ? camera : head, Position3D));
        if (!zox_valid(camera) && zox_has(e, LookHeldEye)) {
            // roaming: the eyes it posed from, its camera's place on its head
            eye = float3_add(eye, float4_rotate_float3(head_world, zox_getv(e, LookHeldEye)));
        }
        const float p = (float) (passed / speed->value);
        // its guard: further out holding an item (HoldingItem, actions/sys/hold.c)
        const swing_pose guard = zox_has(e, HoldingItem) ? swing_guard_held : swing_guard;
        // a reach to the body from the guard, else the swing's pose
        const byte reach = swinging && kind->value == zox_swing_draw && !float3_equals(zox_getv(e, SwingTarget), float3_zero);
        const swing_pose pose = swinging && !reach ? swing_pose_at(&swings[kind->value], p, guard) : guard;
        // the body turned into it before the hands are placed: posed from the shoulders as they'd be untwisted
        //  (a walk's lean reset the chest, arm_control.c), the twist after moved them on, a punch's hit fell
        //  short (0.6 of its reach, tst punch_views)
        const float side_sign = zox_getv(shoulder, LocalPosition3D).x < 0 ? 1 : -1;
        if (palm.blend) {
            palm.twist = palm_twist(&now, palm.point);
        }
        twist->value = float_lerp(pose.twist * side_sign, palm.twist, palm.blend) * weight->value;
        spine_bones spine;
        if (twist->value && spine_bones_find(world, e, &spine)) {
            zox_getm(spine.chest, LocalRotation3D)->value = spine_twist_turn(world, e, twist->value);
        }
        float3 pole;
        if (!swing_arm_target(world, &now, shoulder, head_rotation, look, flip, pose, palm.blend ? &palm : NULL, eye, &pole)) {
            continue;
        }
        if (reach) {
            swing_reach_body(world, &now, e, shoulder, p, pole);
        }
        if (active) {
            swing_weight_ease(weight, lift_by);
        }
        if (off_active) {
            const swing_data off = swing_off(&swings[kind->value]);
            if (swing_arm_target(world, &now, off_shoulder, head_rotation, look, flip, swing_pose_at(&off, p > 1 ? 1 : p, swing_guard), NULL, eye, &pole)) {
                swing_weight_ease(off_weight, lift_by);
            }
        } else if (off_weight && off_weight->value) {
            swing_arm_target(world, &now, off_shoulder, head_rotation, look, flip, swing_guard, NULL, eye, &pole);
        }
    }
    zox_sys_on_end();
} zoxd_system(swing_ik_system);
