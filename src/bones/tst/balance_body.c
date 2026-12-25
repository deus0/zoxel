// A fixture: walk_body.c's bare bodies with a box to be shoved: their physics, a flat floor (y 0), two arms; no game or terrain
//  - zox_tst_balance_begin: count bodies of kinds, settled; zox_tst_balance_run: one frame, the systems that balance a body in
//    their phases' order, its owner moved and turned by physics3's (its drag, spin and balance), its box kept on the floor
//    (a contact's push, not its friction: terrains' collision has that, npcs/tst/balance_fall.c)
//  - zox_tst_balance_boxes: loose boxes (physics3/loose3) on its floor too; zox_tst_balance_wall: a wall across z its arms can find;
//    zox_tst_balance_arm_count: how many arms the next have
//  - zox_tst_balance_kick: its velocity changed as a hit's kick does (physics3_kick)
//  - zox_tst_balance_walk: it walks next frame by a push held at a speed, after balance_system, as the move does (balance_meant)
#define zox_tst_balance_bodies_max 256
#define zox_tst_balance_arms_max 4
typedef struct {
    zox_tst_loco_body body;
    int kind;
    entity head;
    entity arms[zox_tst_balance_arms_max];
    entity hands[zox_tst_balance_arms_max];
    float height;       // its box's middle standing
    float leg;
    float4 last[zox_bones_max];     // each bone's turn on its body last frame
    float fastest;      // radians a second its trunk, head or arms turned against its body, out of limp
    float legs;         // and its legs, stepping
    float slid;         // metres its planted feet moved
    float3 wanted;      // its walk this frame, if it does
    byte walks;
    float3 feet[zox_tst_loco_legs];
    byte planted[zox_tst_loco_legs];
} zox_tst_balance_body;
static zox_tst_balance_body zox_tst_balance[zox_tst_balance_bodies_max];
static byte zox_tst_balance_arm_count = 2;
static entity zox_tst_balance_boxes[zox_tst_balance_bodies_max];
static int zox_tst_balance_box_count = 0;
static float zox_tst_balance_wall = 0;      // its z, 0 none

static void zox_tst_balance_arms(ecs* world, zox_tst_balance_body* b, float leg) {
    const float3 chest = { 0, leg + 0.2f, 0 };
    for (byte i = 0; i < zox_tst_balance_arm_count; i++) {
        const float x = i & 1 ? 0.12f : -0.12f, high = leg - (i / 2) * 0.1f;     // a second pair under the first
        const float3 shoulder = { x, high + 0.3f, 0 }, upper = { x * 1.2f, high + 0.28f, 0 }, elbow = { x * 1.2f, high + 0.16f, 0 }, hand = { x * 1.2f, high + 0.04f, 0 };
        const entity e = b->arms[i] = zox_tst_loco_bone(world, b->body.skeleton, b->body.chest, shoulder, chest);
        const entity arm = zox_tst_loco_bone(world, b->body.skeleton, e, upper, shoulder);
        const entity fore = zox_tst_loco_bone(world, b->body.skeleton, arm, elbow, upper);
        b->hands[i] = zox_tst_loco_bone(world, b->body.skeleton, fore, hand, elbow);
        zox_add(arm, ArmBone);
        zox_add(fore, ArmBone);
        zox_add(b->hands[i], HandBone);
        zox_setv(e, IKTarget, float3_zero);
        zox_setv(e, IKWeight, 0);
        zox_add(e, ShoulderBone);
        zox_setv(e, SwingState, 1);
        zox_setv(e, SwingAngle, 28);
    }
}

static void zox_tst_balance_spawn(ecs* world, zox_tst_balance_body* b, int kind, float3 at) {
    memset(b, 0, sizeof(*b));
    const zox_tst_loco_kind* k = &zox_tst_loco_kinds[kind];
    const float leg = k->upper + k->lower;
    const float half = (leg + 0.5f) * 0.5f;
    zox_tst_loco_raised = half;
    zox_tst_loco_spawn(world, kind);
    b->body = zox_tst_loco[kind];
    b->kind = kind;
    b->leg = leg;
    b->height = half;
    b->head = zox_get_link(world, b->body.skeleton, HeadBoneLink);
    zox_tst_balance_arms(world, b, leg);
    zox_tst_loco_raised = 0;
    const entity e = b->body.owner;
    zox_setv(e, Position3D, ((float3) { at.x, half, at.z }));
    zox_setv(e, Bounds3D, ((float3) { 0.14f, half, k->legs > 2 ? 0.28f : 0.12f }));
    zox_setv(e, Mass, 30);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, Alpha3D, float3_zero);
    zox_setv(e, Gravity3D, zox_default_gravity);
    zox_setv(e, Grounded, ground_state_grounded);
    zox_add(e, Frictioned);
    zox_add(e, Balanced);
}

static const body_balance* zox_tst_balance_of(ecs* world, const zox_tst_balance_body* b) {
    return &zox_get(b->body.skeleton, Balance)->value;
}

static void zox_tst_balance_kick(ecs* world, const zox_tst_balance_body* b, float3 dv, double dt) {
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    physics3_kick(world, b->body.owner, dv);
    zox_delta_time = delta;
}

static void zox_tst_balance_walk(zox_tst_balance_body* b, float3 wanted) {
    b->wanted = wanted;
    b->walks = 1;
}

// off its feet or not in charge of them it doesn't
static void zox_tst_balance_move(ecs* world, zox_tst_balance_body* b, float dt) {
    const entity e = b->body.owner;
    if (b->walks && !zox_has(e, DisableMovement)) {
        const float3 behind = float3_sub(b->wanted, zox_getv(e, Velocity3D));
        const float gap = float3_length(behind);
        const float3 push = float3_add(float3_scale(b->wanted, ground_friction3), gap > 1e-4f ? float3_scale(behind, fminf(19, gap / dt) / gap) : float3_zero);
        Acceleration3D* a = zox_getm(e, Acceleration3D);
        a->value = float3_add(a->value, push);
        balance_meant(world, e, float3_scale(push, physics3_body_step(world, e).g));
    }
    b->walks = 0;
}

// all steady and standing still
static byte zox_tst_balance_calm(ecs* world, int count) {
    for (int i = 0; i < count; i++) {
        if (zox_tst_balance_of(world, &zox_tst_balance[i])->state || float3_length(zox_getv(zox_tst_balance[i].body.owner, Velocity3D)) > 0.01f) {
            return 0;
        }
    }
    return 1;
}

static float zox_tst_balance_tilt(float4 rotation) {
    return acosf(fminf(1, float4_rotate_float3(rotation, float3_up).y)) * radians_to_degrees;
}

static float zox_tst_balance_up(ecs* world, const zox_tst_balance_body* b) {
    return float4_rotate_float3(zox_getv(b->body.owner, Rotation3D), float3_up).y;
}

// the fastest its trunk, head and arms turned against its body this frame, and how far its planted feet slid
static void zox_tst_balance_look(ecs* world, zox_tst_balance_body* b, float dt) {
    const BoneLinks* bones = zox_get(b->body.skeleton, BoneLinks);
    const float4 inverse = quaternion_inverse(zox_getv(b->body.skeleton, Rotation3D));
    const byte limp = zox_has(b->body.skeleton, Limp);
    for (int i = 0; i < bones->length && i < zox_bones_max; i++) {
        byte legs = 0;
        for (entity up = bones->value[i]; !legs && zox_valid(up) && up != b->body.skeleton; up = zox_get_parent(world, up)) {
            legs = zox_has(up, ThighBone);
        }
        const float4 turn = quaternion_rotate(inverse, zox_getv(bones->value[i], Rotation3D));
        const float4 d = quaternion_rotate(quaternion_inverse(b->last[i]), turn);
        if (!limp && float4_length(b->last[i]) > 0.5f) {
            float* fastest = legs ? &b->legs : &b->fastest;
            *fastest = fmaxf(*fastest, 2 * acosf(fminf(1, fabsf(d.w))) / dt);
        }
        b->last[i] = turn;
    }
    for (byte i = 0; i < zox_tst_loco_kinds[b->kind].legs; i++) {
        const entity thigh = b->body.legs[i].thigh;
        const float3 foot = zox_getv(b->body.legs[i].foot, Position3D);
        const byte planted = zox_getv(thigh, IKWeight) > 0.99f && zox_getv(thigh, FootStep) <= 0;
        if (planted && b->planted[i]) {
            const float3 moved = float3_sub(foot, b->feet[i]);
            b->slid += sqrtf(moved.x * moved.x + moved.z * moved.z);
        }
        b->planted[i] = planted;
        b->feet[i] = foot;
    }
}

// the wall: a body's box out of it and stopped by it, its arms' looking answered
static void zox_tst_balance_walls(ecs* world, int count) {
    for (int i = 0; i < count && zox_tst_balance_wall; i++) {
        const zox_tst_balance_body* b = &zox_tst_balance[i];
        Position3D* at = zox_getm(b->body.owner, Position3D);
        const float most = zox_tst_balance_wall - zox_getv(b->body.owner, Bounds3D).z;
        if (at->value.z > most) {
            at->value.z = most;
            zox_getm(b->body.owner, Velocity3D)->value.z = fminf(0, zox_getv(b->body.owner, Velocity3D).z);
        }
        for (byte k = 0; k < zox_tst_balance_arms_max; k++) {
            if (!b->arms[k] || !zox_has(b->arms[k], SurfaceProbe)) {
                continue;
            }
            surface_probe* probe = &zox_getm(b->arms[k], SurfaceProbe)->value;
            const float ahead = probe->to.z - probe->from.z, off = zox_tst_balance_wall - probe->from.z;
            probe->hit = probe->asks && ahead > 0 && off <= ahead;
            if (probe->hit) {
                probe->point = float3_lerp(probe->from, probe->to, off / ahead);
                probe->normal = (float3) { 0, 0, -1 };
            }
        }
    }
}

static void zox_tst_balance_run(ecs* world, int count, double dt) {
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    for (int i = 0; i < count; i++) {
        const float3 v = zox_getv(zox_tst_balance[i].body.owner, Velocity3D);
        const float speed = sqrtf(v.x * v.x + v.z * v.z);
        const entity skeleton = zox_tst_balance[i].body.skeleton;
        zox_setv(skeleton, WalkState, speed >= (zox_getv(skeleton, WalkState) ? 0.15f : 0.4f));
    }
    zox_run(world, zox_id(balance_system));
    zox_run(world, zox_id(handling_system));
    for (int i = 0; i < count; i++) {
        zox_tst_balance_move(world, &zox_tst_balance[i], dt);
    }
    zox_run(world, zox_id(arm_control_system));
    if (zox_tst_balance_box_count) {
        zox_run(world, zox_id(loose_near_system));
        zox_run(world, zox_id(loose3_system));
    }
    for (int i = 0; i < zox_tst_balance_box_count; i++) {
        Acceleration3D* a = zox_getm(zox_tst_balance_boxes[i], Acceleration3D);
        a->value = float3_add(a->value, zox_default_gravity);
    }
    zox_run(world, zox_id(friction3_system));
    zox_run(world, zox_id(balance3_system));
    zox_run(world, zox_id(spin3_damped_system));
    for (int i = 0; i < count; i++) {
        const entity e = zox_tst_balance[i].body.owner;
        const float3 up = float4_rotate_float3(quaternion_inverse(zox_getv(e, Rotation3D)), float3_up);
        const float3 half = zox_getv(e, Bounds3D);
        if (up.y < 0.03f) {
            // flat on its side the floor stops it turning on over
            zox_getm(e, Omega3D)->value = float3_zero;
        }
        zox_getm(e, Position3D)->value.y = fabsf(up.x) * half.x + fabsf(up.y) * half.y + fabsf(up.z) * half.z;
    }
    for (int i = 0; i < zox_tst_balance_box_count; i++) {
        zox_tst_loose_land(world, zox_tst_balance_boxes[i]);
    }
    zox_run(world, zox_id(loose_probe_system));
    zox_tst_balance_walls(world, count);
    zox_run(world, zox_id(spine_lean_system));
    zox_run(world, zox_id(head_steady_system));
    zox_run(world, zox_id(handling_hands_system));
    zox_run(world, zox_id(feet_plant_system));
    zox_run(world, zox_id(arm_ik_system));
    zox_run(world, zox_id(leg_ik_system));
    zox_run(world, zox_id(bone_bodies_system));
    zox_run(world, zox_id(transform3_children_system));
    for (int i = 0; i < count; i++) {
        zox_tst_balance_look(world, &zox_tst_balance[i], dt);
    }
    zox_delta_time = delta;
}

static void zox_tst_balance_begin(ecs* world, const int* kinds, int count, double dt) {
    for (int i = 0; i < count; i++) {
        zox_tst_balance_spawn(world, &zox_tst_balance[i], kinds[i], (float3) { i * 4.0f, 0, 0 });
    }
    zox_tst_balance_run(world, count, dt);
    for (int i = 0; i < count; i++) {
        bone_bodies_add(world, zox_tst_balance[i].body.skeleton);
    }
    for (int f = 0; f < zox_tst_loco_settle; f++) {
        zox_tst_balance_run(world, count, dt);
    }
    for (int i = 0; i < count; i++) {
        zox_tst_balance[i].fastest = zox_tst_balance[i].legs = zox_tst_balance[i].slid = 0;
    }
}

static void zox_tst_balance_end(ecs* world, int count) {
    for (int i = 0; i < count; i++) {
        zox_delete(zox_tst_balance[i].body.owner);
    }
}
