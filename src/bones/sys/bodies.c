// Parts as bodies (doc/design/physics.md Bodies: an active ragdoll), a near skeleton's (SimulationNear, fun/bodies.c)
//  - each bone a body on its joint (Jointed): its Omega3D and Alpha3D its joint's, in its own frame as a body's
//    (physics3_turn), its LocalRotation3D its turn on its parent; the hierarchy keeps it on its pivot (BonePosition),
//    so a joint never comes apart
//  - its pose is its target, what the animation wrote this frame (swings, the spine, ik), kept within its joint's
//    limits (joint_limit: a hinge's bend, a ball's twist and swing, from its part, parts/sys/bones.c); its spin turns
//    it toward it, capped by its muscles (pose matching, bone_body_step): pushed off it, it turns back; a reach (ik,
//    a held head) or a tracked body (XR's) is joined to it (bone_reach)
//  - where it was: as the hierarchy left it (its Rotation3D off its parent's)
//  - its Mass its part's voxels (body_weigh, once its body's are combined), the skeleton's their sum; its inertia from
//    its box (physics3_box_inertia)
//  - limp (Limp: dead, playing dead): no muscles, gravity turns each bone about its joint (its middle a weight on
//    it), its spin dragged, within its limits, held up by the ground under its body (bone_limp_step)
//  - zoxp_bodies: after every pose writer, before the hierarchy places them. No merge before it: its limbs are posed by the same
//    worker (zoxp_locals' ik walks skeletons, tst pose_frame)
#define bone_density 1000.0f    // kg a cubic metre: bodies are about water's

// voxels each bone's part has: the body's BoneNode (each voxel's entry + 1) to its entries' bones (CombineBones), a
//  closed node a whole cube of them
static void bone_voxels_count(const BoneNode* node, const CombineBones* table, byte depth, byte max_depth, uint* counts) {
    if (has_children_BoneNode(node)) {
        const BoneNode* kids = get_children_BoneNode(node);
        for (byte i = 0; i < octree_length; i++) {
            bone_voxels_count(&kids[i], table, depth + 1, max_depth, counts);
        }
        return;
    }
    if (node->value && node->value - 1 < table->length && table->value[node->value - 1] < zox_bones_max) {
        counts[table->value[node->value - 1]] += 1u << (3 * (max_depth - depth));
    }
}

// what poses it by tracking or a reach: itself a held head (XR's view), or its arm's or leg's root its ik moves (IKWeight
//  on a shoulder or thigh, up to 3 above its hand or foot), 0 its body alone
static entity bone_reach(ecs* world, entity bone) {
    if (zox_has(bone, HeadHeld)) {
        return bone;
    }
    for (byte i = 0; i < 4 && zox_valid(bone); i++, bone = zox_get_parent(world, bone)) {
        if (zox_has(bone, IKWeight) && zox_getv(bone, IKWeight) > 0) {
            return bone;
        }
    }
    return 0;
}

// its joint's limits hold it, whatever poses it: all but a held head and an arm's reach (a tracked hand's), a leg's too
//  (its feet planted: ik/sys/leg_ik.c bends it within them)
static inline byte bone_limited(ecs* world, entity bone, entity reach) {
    return zox_has(bone, JointAxis) && (!reach || zox_has(reach, ThighBone));
}

// a skeleton's bones weighed by their parts' voxels (each a voxel of water), its Mass their sum: 0 until its body's
//  voxels are combined (it waits)
static void body_weigh(ecs* world, entity skeleton, const BoneLinks* bones, Mass* total) {
    const entity owner = zox_get_parent(world, skeleton);
    const entity vox = get_skeleton_vox(world, skeleton);
    if (!zox_valid(vox) || !zox_has(vox, BoneNode) || !zox_has(vox, CombineBones) || !zox_has(owner, BlockScale)) {
        return;
    }
    uint counts[zox_bones_max] = { 0 };
    bone_voxels_count(zox_get(vox, BoneNode), zox_get(vox, CombineBones), 0, zox_getv(vox, NodeDepth), counts);
    const float side = zox_getv(owner, BlockScale) * (zox_has(owner, Scale1) ? zox_getv(owner, Scale1) : 1);
    const float voxel = side * side * side * bone_density;
    for (int i = 0; i < bones->length && i < zox_bones_max; i++) {
        if (zox_valid(bones->value[i]) && zox_has(bones->value[i], Mass)) {
            zox_getm(bones->value[i], Mass)->value = 0;
        }
    }
    total->value = 0;
    for (int i = 0; i < bones->length && i < zox_bones_max; i++) {
        if (zox_valid(bones->value[i]) && zox_has(bones->value[i], Mass)) {
            zox_getm(bones->value[i], Mass)->value += counts[i] * voxel;
            total->value += counts[i] * voxel;
        }
    }
    zox_setv(owner, Mass, total->value);    // what loose bodies feel of it (physics3/loose3)
}

// the ground under a limp body: its box's lowest along up
typedef struct {
    float3 up;      // against its gravity
    float gravity;  // metres a second squared
    float floor;    // its box's bottom along up
} bone_ground;

static bone_ground bone_ground_get(ecs* world, entity owner) {
    bone_ground g = { float3_up, 9.8f, -INFINITY };
    if (!zox_valid(owner) || !zox_has(owner, Position3D) || !zox_has(owner, Bounds3D)) {
        return g;
    }
    if (zox_has(owner, Gravity3D) && float3_length(zox_getv(owner, Gravity3D)) > 0) {
        g.up = physics3_up(zox_getv(owner, Gravity3D));
        g.gravity = float3_length(zox_getv(owner, Gravity3D));
    }
    const float3 half = zox_getv(owner, Bounds3D);
    const float3 up = float4_rotate_float3(quaternion_inverse(zox_getv(owner, Rotation3D)), g.up);
    g.floor = float3_dot(zox_getv(owner, Position3D), g.up) - fabsf(up.x) * half.x - fabsf(up.y) * half.y - fabsf(up.z) * half.z;
    return g;
}

// limp: a limb's bone sags to hang under its joint (bone_limp_rate of its angle off it a second, up to bone_limp_spin), within
//  its limits; its end under the ground, the ground turns it up and out instead (a hinge about its axis) and its
//  limb's bones above it too (their Alpha3D: a lift its children ask, bone_limp_lift)
//  - each frame they take a share of its depth out (bone_ground_share, then half as much each up the limb): never
//    more than all of it together, at any frame rate
//  - its depth its part's lowest: its box (BoneSize) or its end
//  - its spin set each frame, never carried: it settles, never swings
#define bone_limp_rate 4.0f     // a second
#define bone_limp_spin 6.0f     // radians a second
#define bone_ground_share 0.5f  // of its depth a frame

// a bone's turn (world) lifting a point under the ground: about its joint, share of its depth this frame (dt)
static float3 bone_limp_raise(float3 joint, float3 end, float depth, float3 up, float share, float dt) {
    const float3 arm = float3_sub(end, joint);
    const float3 raise = float3_cross(arm, up);
    const float reach = float3_length(arm);
    return reach < 1e-4f || float3_length(raise) < 1e-6f ? float3_zero :
        float3_scale(float3_normalize(raise), depth * share / (dt * reach));
}

// a limb's bone (an arm, a leg, the head, from their root down): the trunk's are held by the body's box
static byte bone_limb(ecs* world, entity bone) {
    for (byte i = 0; i < 10 && zox_valid(bone); i++, bone = zox_get_parent(world, bone)) {
        if (zox_has(bone, ShoulderBone) || zox_has(bone, ThighBone) || zox_has(bone, HeadBone)) {
            return 1;
        }
    }
    return 0;
}

// its child's end under the ground (a toe its ankle can't raise): its limb's bones above it asked to lift it next
//  frame (a shin, a thigh; the trunk's held by the body's box), up to bone_limp_chain of them
#define bone_limp_chain 8
static void bone_limp_lift(ecs* world, entity bone, float3 end, float depth, const bone_ground* ground, float dt) {
    float share = bone_ground_share;
    for (byte i = 0; i < bone_limp_chain && zox_valid(bone) && zox_has(bone, Jointed) && zox_has(bone, JointAxis) &&
            bone_limb(world, bone); i++, bone = zox_get_parent(world, bone)) {
        share *= 0.5f;
        const float3 raise = bone_limp_raise(zox_getv(bone, Position3D), end, depth, ground->up, share, dt);
        Alpha3D* asked = zox_getm(bone, Alpha3D);
        asked->value = float3_add(asked->value, float4_rotate_float3(quaternion_inverse(zox_getv(bone, Rotation3D)), raise));
    }
}

// its local turn by a world spin this frame, within its limits
static float4 bone_limp_turn(ecs* world, entity bone, float4 was, float3 spin, float4 rotation, float dt) {
    float4 turned = was;
    physics3_turn(&turned, float3_scale(float4_rotate_float3(quaternion_inverse(rotation), spin), dt), dt);
    if (zox_has(bone, JointAxis)) {
        turned = joint_limit(turned, zox_getv(bone, JointAxis), zox_getv(bone, JointLimits), zox_getv(bone, JointCone));
    }
    return turned;
}

// its depth under the ground turned to rotation (world): its part's lowest, its box's (round its middle, half its
//  BoneSize) or its end's (its middle twice off its joint)
static inline float bone_limp_depth(float3 joint, float4 rotation, float3 middle, float3 half, const bone_ground* ground) {
    const float3 centre = float3_add(joint, float4_rotate_float3(rotation, middle));
    const float3 up = float4_rotate_float3(quaternion_inverse(rotation), ground->up);
    const float box = float3_dot(centre, ground->up) - fabsf(up.x) * half.x - fabsf(up.y) * half.y - fabsf(up.z) * half.z;
    const float end = float3_dot(float3_add(centre, float4_rotate_float3(rotation, middle)), ground->up);
    return ground->floor - float_min(box, end);
}

static void bone_limp_step(ecs* world, entity bone, float4 parent, float4 was, const bone_ground* ground, float dt) {
    const float3 middle = float3_scale(float3_sub(zox_getv(bone, BoneCentre), zox_getv(bone, BonePosition)),
        zox_has(bone, Scale1) ? zox_getv(bone, Scale1) : 1);
    const float4 rotation = zox_getv(bone, Rotation3D);
    const float3 arm = float4_rotate_float3(rotation, middle);
    const float3 joint = zox_getv(bone, Position3D);
    const float3 end = float3_add(joint, float3_scale(arm, 2));
    const float3 half = zox_has(bone, BoneSize) ? float3_scale(zox_getv(bone, BoneSize), zox_has(bone, Scale1) ? zox_getv(bone, Scale1) : 1) :
        float3_zero;
    const float depth = bone_limp_depth(joint, rotation, middle, half, ground);
    Alpha3D* asked = zox_getm(bone, Alpha3D);
    float3 spin = float4_rotate_float3(rotation, asked->value);   // world
    asked->value = float3_zero;
    if (depth > 0) {
        spin = float3_add(spin, bone_limp_raise(joint, end, depth, ground->up, bone_ground_share, dt));
        bone_limp_lift(world, zox_get_parent(world, bone), end, depth, ground, dt);
    } else if (float3_length(spin) < 1e-6f && float3_length(arm) > 1e-4f && bone_limb(world, bone)) {
        const float3 hang = float3_cross(float3_normalize(arm), float3_scale(ground->up, -1));
        const float off = atan2f(float3_length(hang), -float3_dot(float3_normalize(arm), ground->up));
        if (float3_length(hang) > 1e-6f) {
            spin = float3_scale(float3_normalize(hang), off * bone_limp_rate);
        }
    }
    if (zox_has(bone, JointHinge)) {
        const float3 axis = float4_rotate_float3(parent, zox_getv(bone, JointAxis));
        spin = float3_scale(axis, float3_dot(spin, axis));
    }
    const float speed = float3_length(spin);
    if (speed > bone_limp_spin) {
        spin = float3_scale(spin, bone_limp_spin / speed);
    }
    // a turn taking it deeper into the ground is undone (under it, its raise tried the other way round first: a
    //  hinge's axis, a limit's clamp); a lift its children asked never swings it the other way
    float4 turned = bone_limp_turn(world, bone, was, spin, rotation, dt);
    if (bone_limp_depth(joint, quaternion_rotate(parent, turned), middle, half, ground) > float_max(depth, 0) + 1e-4f) {
        spin = depth > 0 ? float3_scale(spin, -1) : float3_zero;
        turned = bone_limp_turn(world, bone, was, spin, rotation, dt);
        if (bone_limp_depth(joint, quaternion_rotate(parent, turned), middle, half, ground) > float_max(depth, 0) + 1e-4f) {
            spin = float3_zero;
            turned = was;
        }
    }
    zox_getm(bone, Omega3D)->value = float4_rotate_float3(quaternion_inverse(rotation), spin);
    zox_getm(bone, LocalRotation3D)->value = turned;
}

// pose matching: a bone's spin toward its pose, bone_pose_rate of its gap a second, its change capped by its muscles
//  (bone_muscle, radians a second squared): a push turns it off its pose, its muscles turn it back; a reach (ik, a
//  held head) or a tracked body (XR's) is joined to its pose
//  - turning to its pose it slows down in time, to its pose's own speed (JointPose, its pose last frame): slowed by
//    its muscles it went past it, a punch turned the chest twice as far as its twist (tst bone_pose)
#define bone_pose_rate 60.0f
#define bone_muscle 120.0f
static void bone_body_step(ecs* world, entity bone, float dt, float rate, byte tracked, const bone_ground* limp) {
    const entity parent = zox_get_parent(world, bone);
    if (!zox_has(bone, Jointed) || !zox_valid(parent) || !zox_has(parent, Rotation3D)) {
        return;
    }
    const float4 was = quaternion_rotate(quaternion_inverse(zox_getv(parent, Rotation3D)), zox_getv(bone, Rotation3D));
    if (limp) {
        bone_limp_step(world, bone, zox_getv(parent, Rotation3D), was, limp, dt);
        return;
    }
    zox_getm(bone, Alpha3D)->value = float3_zero;
    LocalRotation3D* local = zox_getm(bone, LocalRotation3D);
    const entity reach = bone_reach(world, bone);
    if (bone_limited(world, bone, reach)) {
        local->value = joint_limit(local->value, zox_getv(bone, JointAxis), zox_getv(bone, JointLimits), zox_getv(bone, JointCone));
    }
    const float4 pose = local->value;
    JointPose* last = zox_getm(bone, JointPose);
    const float4 posed = last->value;
    last->value = pose;
    Omega3D* omega = zox_getm(bone, Omega3D);
    const float3 gap = physics3_rotation_turn(quaternion_rotate(quaternion_inverse(was), pose));
    const float3 wanted = float3_scale(gap, float_min(rate, 1 / dt));
    if (tracked || reach) {
        omega->value = wanted;
    } else {
        const float3 change = float3_sub(wanted, omega->value);
        const float most = bone_muscle * dt;
        const float length = float3_length(change);
        omega->value = float3_add(omega->value, length > most ? float3_scale(change, most / length) : change);
    }
    // turned by its spin from where it was (its own frame), within its joint's limits
    float4 turned = was;
    physics3_turn(&turned, float3_scale(omega->value, dt), dt);
    local->value = turned;
    // the spin it keeps, toward its pose: enough for what's left to it, or its pose's own (a walking leg's)
    const float left = float3_length(gap);
    if (left > 1e-3f) {
        const float3 way = float3_scale(gap, 1 / left);
        const float along = float3_dot(omega->value, way);
        const float3 moved = physics3_rotation_turn(quaternion_rotate(quaternion_inverse(posed), pose));
        const float most = fmaxf((left - along * dt) * float_min(rate, 1 / dt), fmaxf(0, float3_dot(moved, way) / dt));
        if (along > most) {
            omega->value = float3_sub(omega->value, float3_scale(way, along - most));
        }
    }
    if (bone_limited(world, bone, reach)) {
        local->value = joint_limit(local->value, zox_getv(bone, JointAxis), zox_getv(bone, JointLimits), zox_getv(bone, JointCone));
    }
}

// a limp body's step at most this (seconds): a slow frame's whole step swung a parent past where its children checked
//  the ground (they read its turn from the frame before), sinking them under it; it falls slower on such frames instead
#define bone_limp_dt (1.0f / 60)
void bone_bodies_system(iter* it) {
    zox_sys_on_begin();
    const float dt = (float) zox_delta_time;
    if (!(dt > 0)) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    zox_sys_out(Mass);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BoneLinks, bones);
        zox_sys_o(Mass, mass);
        if (!mass->value) {
            body_weigh(world, e, bones, mass);
        }
        // a tracked body (XR's: its head held, its lean the view's) is joined to its pose; a first person one too, all
        //  the way each frame: the camera on its head turned with whatever its chest and neck lagged (tst touch_punch)
        const entity head = zox_get_link(world, e, HeadBoneLink);
        const byte held = zox_valid(head) && zox_has(head, HeadHeld);
        const byte viewed = !held && zox_valid(head) && zox_valid(zox_get_child_by_id(world, head, zox_id(Camera)));
        const byte tracked = held || viewed;
        const float rate = viewed ? 1 / dt : bone_pose_rate;
        const byte limp = zox_has(e, Limp);
        const bone_ground ground = limp ? bone_ground_get(world, zox_get_parent(world, e)) : (bone_ground) { 0 };
        for (int j = 0; j < bones->length; j++) {
            if (zox_valid(bones->value[j])) {
                bone_body_step(world, bones->value[j], limp ? float_min(dt, bone_limp_dt) : dt, rate, tracked, limp ? &ground : NULL);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(bone_bodies_system);
