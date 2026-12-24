// A skeleton's upper body leans (SpineLean) and its hips shift (HipsShift): XR's body bending and crouching as the
//  player does
//  - the chest (the root bone, the head's parent) turns by the lean about the hips' pivot, which stays put; the hips
//    turn back by it, so they and the legs stay upright (the feet planted, sys/feet.c)
//  - shifted (back bending, down crouching), the chest and all on it moves: the planted feet stay (sys/feet.c), the
//    knees bend (leg_ik.c)
//  - the chest's rest place kept (RestPosition3D), its first frame here only notes it
//  - zoxp_follow: after the lean's writers (zoxp_update: XR's room walk), before the hierarchy places the bones
//  - the neck's place leaned and dropped, now: spine_neck_point (XR's eyes ride it)

typedef struct {
    entity chest;
    entity hips;
    entity head;
} spine_bones;

static inline byte spine_bones_find(ecs* world, entity skeleton, spine_bones* bones) {
    bones->head = zox_get_link(world, skeleton, HeadBoneLink);
    bones->chest = zox_valid(bones->head) ? zox_get_parent(world, bones->head) : 0;
    bones->hips = zox_valid(bones->chest) && zox_has(bones->chest, Bone) ? zox_get_child_by_id(world, bones->chest, zox_id(HipsBone)) : 0;
    return zox_valid(bones->hips);
}

// the chest's local place for a lean and shift: turned about the hips' pivot, moved
static inline float3 spine_chest_position(float3 rest, float3 hips, float4 lean, float3 shift) {
    return float3_add(float3_add(rest, float3_sub(hips, float4_rotate_float3(lean, hips))), shift);
}

// a point on the chest (local to it: a child bone's place) in the skeleton's space for a lean and shift
static inline float3 spine_point_local(ecs* world, const spine_bones* bones, float3 on_chest, float4 lean, float3 shift) {
    const float3 rest = zox_has(bones->chest, RestPosition3D) ? zox_getv(bones->chest, RestPosition3D) : zox_getv(bones->chest, LocalPosition3D);
    const float3 chest = spine_chest_position(rest, zox_getv(bones->hips, LocalPosition3D), lean, shift);
    return float3_add(chest, float4_rotate_float3(lean, on_chest));
}

// the neck (the head bone's pivot) in the skeleton's space for a lean and shift
static inline float3 spine_neck_local(ecs* world, const spine_bones* bones, float4 lean, float3 shift) {
    return spine_point_local(world, bones, zox_getv(bones->head, LocalPosition3D), lean, shift);
}

// a first person player's body adapts to its look: looking up it leans back (of the look's pitch, up to a most), its
//  shoulders under the view so the arm reaches up from below it into the sky, not in from the side (tst guard_pitch)
//  - its head turns back by the lean (head_look_system, look_lean_now): the camera on it keeps its look, and the
//    head still turns to a speaker
//  - not XR's (its body follows the headset, xr/fun/body.c: its shoulders held, IKHeld)
#define look_lean_share 0.4f                            // of the look's pitch up
#define look_lean_most (24 * degrees_to_radians)

// a skeleton's chest lean now: its lean (SpineLean: a look's, XR's body) and how it moves (running:
//  skeleton_motion_lean), not XR's (its body follows the headset: its shoulders held, IKHeld)
static inline float4 spine_lean_now(ecs* world, entity skeleton, float4 lean) {
    const entity shoulder = zox_get_link(world, skeleton, ShoulderBoneLink);
    if (zox_valid(shoulder) && zox_has(shoulder, IKHeld)) {
        return lean;
    }
    return quaternion_rotate(lean, skeleton_motion_lean(world, skeleton));
}

// a first person skeleton's lean by its look, from its camera's pitch (identity for one without LookLean)
static inline float4 look_lean_pitch(ecs* world, entity skeleton) {
    if (!zox_valid(skeleton) || !zox_has(skeleton, LookLean)) {
        return quaternion_identity;
    }
    float4 look;
    if (!first_person_look(world, skeleton, zox_get_link(world, skeleton, HeadBoneLink), &look)) {
        return quaternion_identity;
    }
    const float3 ahead = float4_rotate_float3(look, (float3) { 0, 0, -1 });
    const float pitch = asinf(float_max(-1, float_min(1, ahead.y)));
    const float lean = float_min(look_lean_most, float_max(0, pitch) * look_lean_share);
    return quaternion_from_euler((float3) { -lean, 0, 0 });
}

// all of a first person skeleton's lean now, its look's and how it moves (identity for one without LookLean):
//  head_look_system turns the head back by it the same frame the chest leans by it (spine_lean_now)
float4 look_lean_now(ecs* world, entity skeleton) {
    if (!zox_valid(skeleton) || !zox_has(skeleton, LookLean)) {
        return quaternion_identity;
    }
    return spine_lean_now(world, skeleton, look_lean_pitch(world, skeleton));
}

void look_lean_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity head = zox_get_link(world, e, HeadBoneLink);
        float4 look;
        const byte first_person = first_person_look(world, e, head, &look);
        const entity shoulder = zox_get_link(world, e, ShoulderBoneLink);
        const byte held = zox_valid(shoulder) && zox_has(shoulder, IKHeld);
        if (!first_person || held) {
            if (zox_has(e, LookLean)) {
                zox_remove(e, LookLean);
                zox_setv(e, SpineLean, quaternion_identity);
            }
            continue;
        }
        if (!zox_has(e, LookLean)) {
            zox_add(e, LookLean);
            zox_set(e, SpineLean, { quaternion_identity });
            zox_set(e, HipsShift, { float3_zero });
            continue;
        }
        // its look's only: spine_lean_now adds how it moves (in here too, a running chest leant twice as far as the
        //  head turned back, the view tipped down: tst walk_view)
        zox_setv(e, SpineLean, look_lean_pitch(world, e));
    }
    zox_sys_on_end();
} zoxd_system(look_lean_system);

void spine_lean_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SpineLean);
    zox_sys_in(HipsShift);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SpineLean, lean);
        zox_sys_i(HipsShift, shift);
        spine_bones bones;
        if (!spine_bones_find(world, e, &bones)) {
            continue;
        }
        if (!zox_has(bones.chest, RestPosition3D)) {
            zox_setv(bones.chest, RestPosition3D, zox_getv(bones.chest, LocalPosition3D));
            continue;
        }
        const float3 rest = zox_getv(bones.chest, RestPosition3D);
        const float4 leaned = spine_lean_now(world, e, lean->value);
        zox_getm(bones.chest, LocalRotation3D)->value = leaned;
        zox_getm(bones.chest, LocalPosition3D)->value = spine_chest_position(rest, zox_getv(bones.hips, LocalPosition3D), leaned, shift->value);
        zox_getm(bones.hips, LocalRotation3D)->value = quaternion_inverse(leaned);
    }
    zox_sys_on_end();
} zoxd_system(spine_lean_system);

// the chest's turn by a twist over its lean (swing_ik_system turns it before placing the hands)
static inline float4 spine_twist_turn(ecs* world, entity skeleton, float twist) {
    const float4 lean = spine_lean_now(world, skeleton, zox_has(skeleton, SpineLean) ? zox_getv(skeleton, SpineLean) : quaternion_identity);
    return quaternion_rotate(lean, quaternion_from_euler((float3) { 0, twist, 0 }));
}

// A skeleton's upper body turned about its up (SpineTwist: a punch turning into its strike), over its lean
//  - the chest turns, the hips turn back (the legs stay), and the head turns back by it: its look and a first person
//    camera on it hold still; the head's own turn (head_look.c) is kept, only the twist's change is taken off it
//  - the chest turns about its own place, over the hips (its rest place is kept by spine_lean_system)
void spine_twist_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SpineTwist);
    zox_sys_out(SpineTwistHead);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SpineTwist, twist);
        zox_sys_o(SpineTwistHead, head_twist);
        if (!twist->value && !head_twist->value) {
            continue;
        }
        spine_bones bones;
        if (!spine_bones_find(world, e, &bones)) {
            continue;
        }
        const float4 turn = spine_twist_turn(world, e, twist->value);
        zox_getm(bones.chest, LocalRotation3D)->value = turn;
        zox_getm(bones.hips, LocalRotation3D)->value = quaternion_inverse(turn);
        LocalRotation3D* head = zox_getm(bones.head, LocalRotation3D);
        head->value = quaternion_normalize2(quaternion_rotate(
            quaternion_from_euler((float3) { 0, head_twist->value - twist->value, 0 }), head->value));
        head_twist->value = twist->value;
    }
    zox_sys_on_end();
} zoxd_system(spine_twist_system);
