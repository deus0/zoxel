// tst: leg_joints, a walking body's legs keep to their joints, their feet rolling where an ankle can't bend further
//  (bones/ik sys/leg_ik.c, sys/bodies.c)
//  - each kind of walk_body.c's bodies (long, short, crouched, four legs), its knees and ankles hinges as a generated
//    body's (parts/sys/bones.c), its feet boxes; ankles that bend half as far too, whatever the body's made of
//  - a second and a half fast ahead, then as long sideways: every frame each knee and ankle is within its limits
//  - a foot down: the lower end of its sole stays on the ground, neither under it nor off it, its heel up on some frames
//  - run: bash bsh/tst.sh leg_joints
#define zox_tst_lj_dt (1.0 / 60)
#define zox_tst_lj_frames 180
#define zox_tst_lj_ankles 2
static const float zox_tst_lj_ankle[zox_tst_lj_ankles] = { 1.0f, 0.5f };

typedef struct {
    float past;     // the most a joint was past its limits, radians
    float under;    // the furthest a foot down's sole was under the ground, of its leg
    float over;     // and its lower end off it
    int rolled;     // frames a foot down had an end up
    int down;       // frames a foot was down
} zox_tst_lj_result;
static zox_tst_lj_result zox_tst_lj[zox_tst_lj_ankles][zox_tst_loco_bodies];

static void zox_tst_lj_joint(ecs* world, entity bone, float2 limits, float cone) {
    zox_add(bone, JointHinge);
    zox_setv(bone, JointAxis, ((float3) { 1, 0, 0 }));
    zox_setv(bone, JointLimits, limits);
    zox_setv(bone, JointCone, cone);
}

static float zox_tst_lj_past(ecs* world, entity bone) {
    const float4 turn = zox_getv(bone, LocalRotation3D);
    return zox_tst_loco_angle(turn, bone_joint_limit(world, bone, turn)) * degrees_to_radians;
}

static void zox_tst_lj_measure(ecs* world, int kind, zox_tst_lj_result* r) {
    const zox_tst_loco_kind* body = &zox_tst_loco_kinds[kind];
    const float leg = body->upper + body->lower;
    for (int k = 0; k < body->legs; k++) {
        const ik_leg* l = &zox_tst_loco[kind].legs[k];
        r->past = fmaxf(r->past, fmaxf(zox_tst_lj_past(world, l->calf), zox_tst_lj_past(world, l->foot)));
        if (zox_getv(l->thigh, FootStep) > 0 || zox_getv(l->thigh, IKWeight) < 0.99f) {
            continue;
        }
        const float3 size = zox_getv(l->foot, BoneSize), at = zox_getv(l->foot, Position3D);
        const float3 middle = float3_sub(zox_getv(l->foot, BoneCentre), zox_getv(l->foot, BonePosition));
        float ends[2];      // its heel, its toes
        for (int i = 0; i < 2; i++) {
            const float3 end = { middle.x, middle.y - size.y, middle.z + (i ? size.z : -size.z) };
            ends[i] = (at.y + float4_rotate_float3(zox_getv(l->foot, Rotation3D), end).y - (middle.y - size.y)) / leg;
        }
        const float lower = fminf(ends[0], ends[1]);
        r->under = fmaxf(r->under, -lower);
        r->over = fmaxf(r->over, lower);
        r->rolled += fabsf(ends[0] - ends[1]) > 0.05f;
        r->down++;
    }
}

static byte zox_tst_lj_ready(ecs* world) {
    const int kinds[zox_tst_loco_bodies] = { 0, 1, 2, 3, 4 };
    const zox_tst_loco_part ahead = { .velocity = { 0, 0, 2 } }, aside = { .velocity = { 1, 0, 0 } };
    for (int a = 0; a < zox_tst_lj_ankles; a++) {
        zox_tst_loco_begin(world, kinds, zox_tst_loco_bodies, zox_tst_lj_dt);
        for (int i = 0; i < zox_tst_loco_bodies; i++) {
            const float leg = zox_tst_loco_kinds[i].upper + zox_tst_loco_kinds[i].lower;
            for (int k = 0; k < zox_tst_loco_kinds[i].legs; k++) {
                const ik_leg* l = &zox_tst_loco[i].legs[k];
                zox_tst_lj_joint(world, l->calf, (float2) { -0.3f, 3 }, 0.4f);
                zox_tst_lj_joint(world, l->foot, (float2) { -zox_tst_lj_ankle[a], zox_tst_lj_ankle[a] }, 0.6f);
                zox_setv(l->foot, BoneSize, float3_scale((float3) { 0.1f, 0.05f, 0.2f }, leg));
                zox_setv(l->foot, BoneCentre, float3_add(zox_getv(l->foot, BonePosition), float3_scale((float3) { 0, -0.05f, 0.1f }, leg)));
            }
            zox_tst_lj[a][i] = (zox_tst_lj_result) { 0 };
        }
        for (int f = 0; f < zox_tst_lj_frames; f++) {
            for (int i = 0; i < zox_tst_loco_bodies; i++) {
                zox_tst_loco_move(world, i, f < zox_tst_lj_frames / 2 ? &ahead : &aside, zox_tst_lj_dt);
            }
            zox_tst_loco_run(world, zox_tst_lj_dt);
            for (int i = 0; i < zox_tst_loco_bodies; i++) {
                zox_tst_lj_measure(world, i, &zox_tst_lj[a][i]);
            }
        }
        zox_tst_loco_end(world, kinds, zox_tst_loco_bodies);
    }
    return 1;
}

static void zox_tst_lj_check(ecs* world) {
    (void) world;
    for (int a = 0; a < zox_tst_lj_ankles; a++) {
        int rolled = 0;
        for (int i = 0; i < zox_tst_loco_bodies; i++) {
            const zox_tst_lj_result* r = &zox_tst_lj[a][i];
            const char* name = zox_tst_loco_kinds[i].name;
            zox_log("[tst] [metric] leg_joints: %s, ankles to [%.1f]: past a limit [%.3f], a sole under the ground [%.1f]%% of its leg, off it [%.1f]%%, rolled [%i] of [%i] frames",
                name, zox_tst_lj_ankle[a], r->past, r->under * 100, r->over * 100, r->rolled, r->down);
            zox_tst_check(r->past < 0.01f, "%s, ankles to [%.1f], a joint was [%.3f] past its limits", name, zox_tst_lj_ankle[a], r->past);
            zox_tst_check(r->down > 0 && r->under < 0.03f && r->over < 0.03f, "%s, ankles to [%.1f], of [%i] frames down a sole was [%.3f] of its leg under the ground, [%.3f] off it",
                name, zox_tst_lj_ankle[a], r->down, r->under, r->over);
            rolled += r->rolled;
        }
        zox_tst_check(rolled > 0, "ankles to [%.1f], no foot rolled: the test tells nothing", zox_tst_lj_ankle[a]);
    }
}

void zox_tsts_leg_joints(ecs* world) {
    (void) world;
    zox_tst_add("leg_joints", zox_tst_lj_ready, zox_tst_lj_check, 10);
    zox_tst_set_setup("leg_joints", NULL, 1);
}
