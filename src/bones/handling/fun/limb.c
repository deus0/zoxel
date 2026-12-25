// A limb that takes hold of things: an arm (a shoulder down to its hand, any length), or a body's head without one
#define handling_limbs_most 8
#define handling_reach_share 0.94f      // of an arm's length it holds things at
#define handling_shrug 1.25f            // of it, its shoulder moving after them (ik_shoulder_reach): further it's torn off

typedef struct {
    entity root;            // the shoulder or the head: its LimbHold's on it
    entity tip;             // the hand or the head
    byte is_head;
    byte right;             // on -x
    float3 rest;            // its shoulder (a head: its mouth), the body standing straight, the world
    float3 mouth;           // a head's, off its place, the world: it's kept level (sys/head_steady.c)
    float3 shoulder;        // where it is now, bent and leaned (a head: its mouth)
    float length;           // from there to its palm; a head's nothing
    float4 rotation;        // its tip's as it's posed now
    float3 palm;            // its palm's (a mouth's) middle, off its bone's place, the bone's space
    float3 palm_now;        // where that is now, the world
} handling_limb;

static byte limb_get(ecs* world, const skeleton_now* now, entity skeleton, entity root, handling_limb* limb) {
    if (!zox_has(root, LimbHold) || zox_has(root, IKHeld)) {
        return 0;
    }
    ik_arm arm;
    *limb = (handling_limb) { .root = root, .tip = root, .is_head = zox_has(root, HeadBone) };
    if (!limb->is_head) {
        if (!ik_arm_find(world, root, &arm)) {
            return 0;
        }
        limb->tip = arm.bones[arm.length - 1];
        const float3 elbow = zox_getv(arm.bones[arm.length - 2], Position3D);
        limb->length = float3_distance(zox_getv(root, Position3D), elbow) + float3_distance(elbow, zox_getv(limb->tip, Position3D));
        limb->right = zox_getv(root, LocalPosition3D).x < 0;
    }
    const float scale = zox_has(root, Scale1) ? zox_getv(root, Scale1) : 1;
    // a hand's palm is its +z face at rest, a mouth its head's front
    limb->palm = float3_scale(float3_add(float3_sub(zox_getv(limb->tip, BoneCentre), zox_getv(limb->tip, BonePosition)),
        (float3) { 0, 0, zox_getv(limb->tip, BoneSize).z }), scale);
    const float3 rest = float3_scale(zox_getv(root, BonePosition), scale);
    limb->rest = float3_add(now->now_position, float4_rotate_float3(now->now_rotation, limb->is_head ? float3_add(rest, limb->palm) : rest));
    limb->rotation = skeleton_now_rotation(now, zox_getv(limb->tip, Rotation3D));
    limb->palm_now = float3_add(skeleton_now_point(now, zox_getv(limb->tip, Position3D)), float4_rotate_float3(limb->rotation, limb->palm));
    limb->mouth = limb->is_head ? float4_rotate_float3(now->now_rotation, limb->palm) : float3_zero;
    limb->shoulder = limb->is_head ? limb->palm_now : ik_shoulder_rest_point(world, now, skeleton, root);
    return 1;
}

// a body's limbs, all its arms or its head
static int limbs_get(ecs* world, const skeleton_now* now, entity skeleton, handling_limb* limbs) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    int count = 0;
    for (int i = 0; i < bones->length && count < handling_limbs_most; i++) {
        count += zox_valid(bones->value[i]) && limb_get(world, now, skeleton, bones->value[i], &limbs[count]);
    }
    return count;
}

// its bones that can hold things told so, as its body's made near (fun/bodies.c)
void limbs_add(ecs* world, entity skeleton) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    byte arms = 0;
    for (int i = 0; i < bones->length; i++) {
        ik_arm arm;
        const entity bone = bones->value[i];
        if (zox_valid(bone) && zox_has(bone, ShoulderBone) && ik_arm_find(world, bone, &arm)) {
            zox_set(bone, LimbHold, { { 0 } });
            zox_set(bone, SurfaceProbe, { { 0 } });
            arms = 1;
        }
    }
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    if (!arms && zox_valid(head)) {
        zox_set(head, LimbHold, { { 0 } });
    }
}

void limbs_remove(ecs* world, entity skeleton) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (zox_valid(bone) && zox_has(bone, LimbHold)) {
            if (zox_get(bone, LimbHold)->value.blend > 0 && zox_has(bone, IKWeight)) {
                zox_setv(bone, IKWeight, 0);
            }
            zox_remove(bone, LimbHold);
            zox_remove(bone, SurfaceProbe);
        }
    }
}

// where a limb's palm goes for a place it's to touch: its wrist's point and its hand's turn, the palm flat on it, its
//  fingers the way the arm comes
static float3 limb_wrist(const handling_limb* limb, float3 palm, float3 out, float4* turn) {
    float3 fingers = physics3_flatten(float3_sub(palm, limb->shoulder), out);
    fingers = float3_length(fingers) > 0.02f ? float3_normalize(fingers) : physics3_flatten(float3_up, out);
    if (float3_length(fingers) < 0.01f) {
        fingers = float3_forward;
    }
    *turn = ik_turn_to((float3) { limb->right ? -1 : 1, 0, 0 }, (float3) { 0, 0, -1 }, float3_scale(out, -1), fingers);
    const float4 hand = quaternion_rotate(*turn, ik_hand_rest_to_target(limb->right));
    return float3_sub(palm, float4_rotate_float3(hand, limb->palm));
}
