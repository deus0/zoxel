// tst: feet_planted, a standing body's feet stay planted as it shifts, stepping back under it (bones/ik sys/feet.c)
//  - one body of bare bones (walk_body.c), a frame run at a time, its feet's places in the world noted once it settled
//  - its spine leaned (SpineLean, as XR's body bends): both feet are where they were
//  - shifted slowly sideways, no walk: each foot steps after its hip, one at a time, held all the while (not let go and
//    replanted); still again they settle back under it (feet_settle_distance)
//  - the wrong outcome told apart: without PlantFeet the same shift takes its feet with it, none of them stepping
//  - run: bash bsh/tst.sh feet_planted
#define zox_tst_fp_dt (1.0 / 60)

typedef struct {
    float leant;        // how far a foot moved, leant over, metres
    float leaning;      // and at most on the way
    float under;        // the furthest from its place, shifted and still, of its leg
    float held;         // the least its feet were held
    float slid;         // the most a foot down moved in a frame, of its leg
    int steps, both;    // steps begun, frames both feet were off the ground
} zox_tst_fp_result;
static zox_tst_fp_result zox_tst_fp[2];     // planted, and not

static void zox_tst_fp_run(ecs* world, byte planted) {
    const int kind = 0;
    zox_tst_fp_result* r = &zox_tst_fp[planted];
    *r = (zox_tst_fp_result) { .held = 1 };
    zox_tst_loco_begin(world, &kind, 1, zox_tst_fp_dt);
    const zox_tst_loco_body* b = &zox_tst_loco[kind];
    if (!planted) {
        bone_bodies_remove(world, b->skeleton);
        zox_tst_loco_run(world, zox_tst_fp_dt);
    }
    const float leg = ik_leg_length(world, &b->legs[0]);
    float3 was[2];
    byte down[2] = { 0 };
    for (int k = 0; k < 2; k++) {
        was[k] = zox_getv(b->legs[k].foot, Position3D);
    }
    zox_setv(b->skeleton, HipsShift, float3_zero);
    zox_setv(b->skeleton, SpineLean, quaternion_from_euler((float3) { 0.4f, 0, 0.2f }));
    for (int f = 0; f < 20; f++) {
        zox_tst_loco_run(world, zox_tst_fp_dt);
        r->leant = 0;       // as it ends: snapped over in a frame its hips lag a few, its feet with them (bugs.md)
        for (int k = 0; k < 2; k++) {
            r->leant = fmaxf(r->leant, float3_distance(zox_getv(b->legs[k].foot, Position3D), was[k]));
            r->leaning = fmaxf(r->leaning, r->leant);
        }
    }
    zox_setv(b->skeleton, SpineLean, quaternion_identity);
    for (int f = 0; f < 20; f++) {
        zox_tst_loco_run(world, zox_tst_fp_dt);
    }
    for (int f = 0; f < 180; f++) {
        zox_setv(b->owner, Velocity3D, ((float3) { f < 120 ? 0.2f : 0, 0, 0 }));    // 40cm, then still
        zox_tst_loco_run(world, zox_tst_fp_dt);
        int stepping = 0;
        for (int k = 0; k < 2; k++) {
            const float3 foot = zox_getv(b->legs[k].foot, Position3D);
            const byte steps = zox_getv(b->legs[k].thigh, FootStep) > 0;
            stepping += steps;
            r->steps += steps && down[k];
            if (!steps && down[k]) {
                r->slid = fmaxf(r->slid, float3_distance(foot, was[k]) / leg);
            }
            down[k] = !steps;
            was[k] = foot;
            r->held = fminf(r->held, zox_getv(b->legs[k].thigh, IKWeight));
        }
        r->both += stepping > 1;
    }
    for (int k = 0; k < 2; k++) {
        const float3 place = float3_sub(was[k], zox_getv(b->owner, Position3D)), rest = zox_getv(b->legs[k].foot, BonePosition);
        r->under = fmaxf(r->under, sqrtf(powf(place.x - rest.x, 2) + powf(place.z - rest.z, 2)) / leg);
    }
    zox_tst_loco_end(world, &kind, 1);
}

static byte zox_tst_fp_ready(ecs* world) {
    zox_tst_fp_run(world, 1);
    zox_tst_fp_run(world, 0);
    return 1;
}

static void zox_tst_fp_check(ecs* world) {
    (void) world;
    const zox_tst_fp_result* r = &zox_tst_fp[1];
    zox_log("[tst] [metric] feet_planted: leant a foot moved [%.4f]m, at most [%.4f] on the way; shifted [%i] steps, both at once [%i] frames, held at least [%.2f], a foot down moved [%.2f]%% of its leg a frame, [%.1f]%% from its place after",
        r->leant, r->leaning, r->steps, r->both, r->held, r->slid * 100, r->under * 100);
    zox_tst_check(r->leant < 0.01f, "leant over, a planted foot moved [%.4f]m", r->leant);
    zox_tst_check(r->steps >= 2, "shifted 40cm its feet took [%i] steps", r->steps);
    zox_tst_check(!r->both, "both feet stepped at once [%i] frames", r->both);
    zox_tst_check(r->held > 0.99f, "its feet were let go [%.2f]", r->held);
    zox_tst_check(r->slid < 0.01f, "a foot down moved [%.3f] of its leg in a frame", r->slid);
    zox_tst_check(r->under <= feet_settle_distance + 0.01f, "still, a foot is [%.3f] of its leg from its place", r->under);
    zox_tst_check(!zox_tst_fp[0].steps && zox_tst_fp[0].slid > 0.005f, "not planted, its feet took [%i] steps and moved [%.4f]: the test tells nothing",
        zox_tst_fp[0].steps, zox_tst_fp[0].slid);
}

void zox_tsts_feet_planted(ecs* world) {
    (void) world;
    zox_tst_add("feet_planted", zox_tst_fp_ready, zox_tst_fp_check, 10);
    zox_tst_set_manual("feet_planted");
    zox_tst_set_setup("feet_planted", NULL, 1);
}
