// manual test: locomotion_shoved, what happens to a body that isn't its own walking (ik/sys/feet.c): its feet after
//  - the locomotion course's bodies (locomotion.c), a person, four legs and one with no legs, on flat ground at 60
//    frames a second: shoved sideways, thrown up and landing, limp and up again, its bone bodies taken and given back
//    as it walks (near, further off, near), a foot's ground a step up (FootLift, as terrains' collision_feet sets it)
//  - after each it stands: every foot held, on its ground, under its body; in the air and limp they're let go
//  - logs the fastest a foot moved against its body
//  - run: bash bsh/tst.sh locomotion_shoved
#define zox_tst_shoved_bodies 3
#define zox_tst_shoved_step 0.12f       // metres, the step's height
static const int zox_tst_shoved_kinds[zox_tst_shoved_bodies] = { 0, 4, zox_tst_loco_no_legs };
enum { zox_tst_shoved_push, zox_tst_shoved_throw, zox_tst_shoved_limp, zox_tst_shoved_far, zox_tst_shoved_stair, zox_tst_shoved_parts };
static const char* zox_tst_shoved_names[zox_tst_shoved_parts] = { "shoved", "thrown up", "limp", "far and near", "on a step" };
static const int zox_tst_shoved_frames[zox_tst_shoved_parts] = { 150, 150, 150, 210, 60 };
static int zox_tst_shoved_settling = 0, zox_tst_shoved_at = 0, zox_tst_shoved_frame = 0;
typedef struct {
    float fastest;      // metres a second a foot moved against its body
    float least;        // the least its feet were held
    float weight;       // at the end, the least
    float off, under;   // at the end, the most from its ground and from under its body, of its leg
} zox_tst_shoved_measure;
static zox_tst_shoved_measure zox_tst_shoved[zox_tst_shoved_parts][zox_tst_shoved_bodies];

static void zox_tst_shoved_move(ecs* world, const zox_tst_loco_body* b, float dt) {
    const int f = zox_tst_shoved_frame;
    const float t = f * dt;
    float3 velocity = float3_zero;
    switch (zox_tst_shoved_at) {
        case zox_tst_shoved_push:
            velocity.x = t < 1 ? 2.5f * expf(-4 * t) : 0;
            break;
        case zox_tst_shoved_throw:
            // up as fast as it comes down: back on the ground
            velocity.y = f < 40 ? 3.0f * (1 - (f + 0.5f) / 20) : 0;
            velocity.z = f < 40 ? 1 : 0;
            // as its physics tells it: off the ground at the top too
            zox_setv(b->owner, Grounded, f < 40 ? 0 : ground_state_grounded);
            break;
        case zox_tst_shoved_limp:
            if (f == 1) {
                zox_add(b->skeleton, Limp);
            } else if (f == 50) {
                zox_remove(b->skeleton, Limp);
            }
            break;
        case zox_tst_shoved_far:
            velocity.z = f < 120 ? 1.3f : 0;
            if (f == 40) {
                bone_bodies_remove(world, b->skeleton);
            } else if (f == 80) {
                bone_bodies_add(world, b->skeleton);
            }
            break;
        case zox_tst_shoved_stair:
            if (!f && zox_valid(b->legs[0].thigh)) {
                zox_setv(b->legs[0].thigh, FootLift, zox_tst_shoved_step);
            }
            break;
    }
    zox_setv(b->owner, Velocity3D, velocity);
    zox_setv(b->skeleton, WalkState, sqrtf(velocity.x * velocity.x + velocity.z * velocity.z) >= (zox_getv(b->skeleton, WalkState) ? 0.15f : 0.4f));
}

static void zox_tst_shoved_look(ecs* world, int i, float dt) {
    zox_tst_shoved_measure* m = &zox_tst_shoved[zox_tst_shoved_at][i];
    const int kind = zox_tst_shoved_kinds[i];
    zox_tst_loco_body* b = &zox_tst_loco[kind];
    const float leg = zox_tst_loco_kinds[kind].upper + zox_tst_loco_kinds[kind].lower;
    const float3 at = zox_getv(b->skeleton, Position3D);
    m->least = zox_tst_shoved_frame ? m->least : 1;
    m->weight = 1;
    m->off = m->under = 0;
    for (int k = 0; k < zox_tst_loco_kinds[kind].legs; k++) {
        const float3 place = float3_sub(zox_getv(b->legs[k].foot, Position3D), at);
        const float weight = zox_getv(b->legs[k].thigh, IKWeight);
        if (zox_tst_shoved_at || zox_tst_shoved_frame) {
            m->fastest = fmaxf(m->fastest, float3_distance(place, b->foot[k]) / dt);
        }
        b->foot[k] = place;
        m->least = fminf(m->least, weight);
        m->weight = fminf(m->weight, weight);
        const float3 rest = zox_getv(b->legs[k].foot, BonePosition);
        m->off = fmaxf(m->off, fabsf(place.y + at.y - zox_getv(b->legs[k].thigh, FootLift)) / leg);
        m->under = fmaxf(m->under, sqrtf(powf(place.x - rest.x, 2) + powf(place.z - rest.z, 2)) / leg);
    }
}

static byte zox_tst_shoved_ready(ecs* world) {
    const float dt = 1.0f / 60;
    zox_tst_step(dt);
    zox_tst_waiting = "the bodies shoved about";
    if (zox_tst_shoved_settling <= 40) {
        for (int i = 0; i < zox_tst_shoved_bodies; i++) {
            if (!zox_tst_shoved_settling) {
                zox_tst_loco_spawn(world, zox_tst_shoved_kinds[i]);
            } else if (zox_tst_shoved_settling == 2) {
                bone_bodies_add(world, zox_tst_loco[zox_tst_shoved_kinds[i]].skeleton);
            }
        }
        zox_tst_shoved_settling++;
        return 0;
    }
    for (int i = 0; i < zox_tst_shoved_bodies; i++) {
        zox_tst_shoved_look(world, i, dt);
        zox_tst_shoved_move(world, &zox_tst_loco[zox_tst_shoved_kinds[i]], dt);
    }
    zox_tst_progress(zox_tst_shoved_at * 1000 + zox_tst_shoved_frame);
    if (++zox_tst_shoved_frame >= zox_tst_shoved_frames[zox_tst_shoved_at]) {
        zox_tst_shoved_frame = 0;
        zox_tst_shoved_at++;
    }
    return zox_tst_shoved_at >= zox_tst_shoved_parts;
}

static void zox_tst_shoved_check(ecs* world) {
    for (int p = 0; p < zox_tst_shoved_parts; p++) {
        for (int i = 0; i < zox_tst_shoved_bodies; i++) {
            const zox_tst_loco_kind* kind = &zox_tst_loco_kinds[zox_tst_shoved_kinds[i]];
            if (!kind->legs) {
                continue;
            }
            const zox_tst_shoved_measure* m = &zox_tst_shoved[p][i];
            const char* part = zox_tst_shoved_names[p];
            zox_log("[tst] [metric] locomotion_shoved: %s, %s: feet at most [%.1f] metres a second against its body, held at least [%.2f]; after [%.2f], [%.1f]%% of its leg off its ground, [%.1f]%% from under it",
                kind->name, part, m->fastest, m->least, m->weight, m->off * 100, m->under * 100);
            zox_tst_check(m->weight > 0.99f, "%s, %s: its feet aren't held after [%.2f]", kind->name, part, m->weight);
            zox_tst_check(m->off < 0.05f, "%s, %s: after, a foot is [%.1f]%% of its leg off its ground", kind->name, part, m->off * 100);
            zox_tst_check(m->under < 0.08f, "%s, %s: after, a foot is [%.1f]%% of its leg from under it", kind->name, part, m->under * 100);
            const byte lets_go = p == zox_tst_shoved_throw || p == zox_tst_shoved_limp || p == zox_tst_shoved_far;
            zox_tst_check(lets_go ? m->least < 0.5f : m->least > 0.99f, "%s, %s: its feet were held [%.2f]", kind->name, part, m->least);
        }
    }
    const zox_tst_loco_body* none = &zox_tst_loco[zox_tst_loco_no_legs];
    const float3 hips = float3_sub(zox_getv(none->hips, Position3D), zox_getv(none->skeleton, Position3D));
    zox_tst_check(float3_distance(hips, zox_getv(none->hips, BonePosition)) < 0.05f, "with no legs, its hips are [%.2f] from their place",
        float3_distance(hips, zox_getv(none->hips, BonePosition)));
}

void zox_tsts_locomotion_shoved(ecs* world) {
    zox_tst_add("locomotion_shoved", zox_tst_shoved_ready, zox_tst_shoved_check, 90);
    zox_tst_set_manual("locomotion_shoved");
    zox_tst_set_setup("locomotion_shoved", NULL, 1);
}
