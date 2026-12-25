// manual test: balance_shoved, bodies shoved from every side catch themselves, and past that fall and get up (sys/balance.c)
//  - balance_body.c's: a person, one with short legs, one with long, one crouched, one with four legs, one with none; on their
//    own flat floor at a fixed step, the same every run
//  - from 8 sides each: as hard as a hit's kick knocks one back (3.5 metres a second, combat/fun): all stay up; far harder: those
//    with legs go over the way they're pushed and get up again, one without stays up
//  - from 4 by a push held a moment, by two hits running, and by a hit at 30 and 15 frames a second
//  - after each it's steady and upright, its feet back under it. Its trunk, head and arms never turn faster than their muscles
//    let them out of limp: no pose jumps between standing, stumbling, falling and getting up; its legs step fast but don't jump
//  - logs how long each takes, its steps, how far it tips, how level its head stays and how far planted feet slide
//  - run: bash bsh/tst.sh balance_shoved
#define zox_tst_balance_shoved_bodies 6
#define zox_tst_balance_shoved_sides 8
#define zox_tst_balance_shoved_frames 360       // at 60 a second, at the most
#define zox_tst_balance_shoved_calm 0.6f        // seconds steady ends it: its feet are home
#define zox_tst_balance_shoved_hit 3.5f         // metres a second
#define zox_tst_balance_shoved_hard 14.0f
#define zox_tst_balance_shoved_push 60.0f       // metres a second squared, for zox_tst_balance_shoved_push_time
#define zox_tst_balance_shoved_push_time 0.15f
#define zox_tst_balance_shoved_turn_most 30.0f  // radians a second
#define zox_tst_balance_shoved_legs_most 95.0f  // and a leg stepping to catch it (one that jumped to its place was over 100)

enum { zox_tst_balance_shoved_a_hit, zox_tst_balance_shoved_a_hard, zox_tst_balance_shoved_a_push, zox_tst_balance_shoved_two_hits, zox_tst_balance_shoved_hit_30, zox_tst_balance_shoved_hit_15, zox_tst_balance_shoved_parts };
static const char* zox_tst_balance_shoved_names[zox_tst_balance_shoved_parts] = { "a hit", "a hard shove", "a push held", "two hits running", "a hit at 30 a second", "a hit at 15 a second" };

typedef struct {
    byte stumbled, fell, got_up, steady;    // how many sides
    int steps;
    float longest;      // seconds till it's steady, the most
    float tip;          // of its leg, the most
    float level;        // degrees its head was off level, up, the most
    float turned;       // radians a second its trunk, head and arms turned, the most
    float legs;         // its legs, stepping
    float slid;         // metres its planted feet slid, the most
    float off;          // its feet from their places after, of its leg, the most
    float astray;       // the most it went over off the push's way, from any side (0 along it, 1 across, 2 against)
} zox_tst_balance_shoved_measure;
static zox_tst_balance_shoved_measure zox_tst_balance_shoved[zox_tst_balance_shoved_parts][zox_tst_balance_shoved_bodies];

// a hit and a hard shove from every side, the rest from every other
static int zox_tst_balance_shoved_step(int part) {
    return part > zox_tst_balance_shoved_a_hard ? 2 : 1;
}

static float3 zox_tst_balance_shoved_way(int side) {
    const float angle = side * (float) M_PI * 2 / zox_tst_balance_shoved_sides;
    return (float3) { sinf(angle), 0, cosf(angle) };
}

static void zox_tst_balance_shoved_after(ecs* world, zox_tst_balance_shoved_measure* m, const zox_tst_balance_body* b) {
    const byte steady = zox_tst_balance_of(world, b)->state == balance_steady && zox_tst_balance_up(world, b) > 0.99f;
    m->steady += steady;
    m->turned = fmaxf(m->turned, b->fastest);
    m->legs = fmaxf(m->legs, b->legs);
    m->slid = fmaxf(m->slid, b->slid);
    const float3 at = zox_getv(b->body.skeleton, Position3D);
    const float4 back = quaternion_inverse(zox_getv(b->body.skeleton, Rotation3D));
    for (byte k = 0; k < zox_tst_loco_kinds[b->kind].legs; k++) {
        const float3 foot = float4_rotate_float3(back, float3_sub(zox_getv(b->body.legs[k].foot, Position3D), at));
        m->off = fmaxf(m->off, float3_distance(foot, zox_getv(b->body.legs[k].foot, BonePosition)) / b->leg);
    }
}

static void zox_tst_balance_shoved_run(ecs* world, int part, int side) {
    const int kinds[zox_tst_balance_shoved_bodies] = { 0, 1, 2, 3, 4, zox_tst_loco_no_legs };
    const float dt = part == zox_tst_balance_shoved_hit_30 ? 1.0f / 30 : (part == zox_tst_balance_shoved_hit_15 ? 1.0f / 15 : 1.0f / 60);
    const float3 way = zox_tst_balance_shoved_way(side);
    byte stepping[zox_tst_balance_shoved_bodies][zox_tst_loco_legs] = { { 0 } }, fell[zox_tst_balance_shoved_bodies] = { 0 }, stumbled[zox_tst_balance_shoved_bodies] = { 0 };
    float last[zox_tst_balance_shoved_bodies] = { 0 };
    zox_tst_balance_begin(world, kinds, zox_tst_balance_shoved_bodies, dt);
    float calm = 0;
    for (int f = 0; f * dt * 60 < zox_tst_balance_shoved_frames && calm < zox_tst_balance_shoved_calm; f++) {
        for (int i = 0; i < zox_tst_balance_shoved_bodies; i++) {
            const zox_tst_balance_body* b = &zox_tst_balance[i];
            const byte again = part == zox_tst_balance_shoved_two_hits && f == 20;
            if (part == zox_tst_balance_shoved_a_push && f * dt < zox_tst_balance_shoved_push_time) {
                Acceleration3D* push = zox_getm(b->body.owner, Acceleration3D);
                push->value = float3_add(push->value, float3_scale(way, zox_tst_balance_shoved_push));
            } else if (part != zox_tst_balance_shoved_a_push && (!f || again)) {
                zox_tst_balance_kick(world, b, float3_scale(way, part == zox_tst_balance_shoved_a_hard ? zox_tst_balance_shoved_hard : (part == zox_tst_balance_shoved_two_hits ? 2.5f : zox_tst_balance_shoved_hit)), dt);
            }
        }
        zox_tst_balance_run(world, zox_tst_balance_shoved_bodies, dt);
        calm = zox_tst_balance_calm(world, zox_tst_balance_shoved_bodies) ? calm + dt : 0;
        for (int i = 0; i < zox_tst_balance_shoved_bodies; i++) {
            const zox_tst_balance_body* b = &zox_tst_balance[i];
            const body_balance* now = zox_tst_balance_of(world, b);
            zox_tst_balance_shoved_measure* m = &zox_tst_balance_shoved[part][i];
            const float3 up = float4_rotate_float3(zox_getv(b->body.owner, Rotation3D), float3_up);
            if (now->state >= balance_falling && !fell[i]) {
                fell[i] = 1;
            }
            if (now->state == balance_falling && up.y < 0.8f) {
                m->astray = fmaxf(m->astray, 1 - float3_dot(float3_normalize((float3) { up.x, 0, up.z }), way));
            }
            stumbled[i] |= now->state == balance_unsteady;
            last[i] = now->state ? (f + 1) * dt : last[i];
            m->tip = fmaxf(m->tip, float3_length(now->tip) / b->leg);
            if (now->state < balance_falling && !fell[i]) {
                m->level = fmaxf(m->level, acosf(fminf(1, float4_rotate_float3(zox_getv(b->head, Rotation3D), float3_up).y)) * radians_to_degrees);
            }
            for (byte k = 0; k < zox_tst_loco_kinds[b->kind].legs; k++) {
                const byte steps = zox_getv(b->body.legs[k].thigh, FootStep) > 0;
                m->steps += steps && !stepping[i][k];
                stepping[i][k] = steps;
            }
        }
    }
    for (int i = 0; i < zox_tst_balance_shoved_bodies; i++) {
        zox_tst_balance_shoved_measure* m = &zox_tst_balance_shoved[part][i];
        m->stumbled += stumbled[i];
        m->fell += fell[i];
        m->got_up += fell[i] && zox_tst_balance_up(world, &zox_tst_balance[i]) > 0.99f && !zox_has(zox_tst_balance[i].body.owner, DisableMovement);
        m->longest = fmaxf(m->longest, last[i]);
        zox_tst_balance_shoved_after(world, m, &zox_tst_balance[i]);
    }
    zox_tst_balance_end(world, zox_tst_balance_shoved_bodies);
}

static byte zox_tst_balance_shoved_ready(ecs* world) {
    for (int part = 0; part < zox_tst_balance_shoved_parts; part++) {
        for (int side = 0; side < zox_tst_balance_shoved_sides; side += zox_tst_balance_shoved_step(part)) {
            zox_tst_balance_shoved_run(world, part, side);
        }
    }
    return 1;
}

static void zox_tst_balance_shoved_check(ecs* world) {
    (void) world;
    for (int part = 0; part < zox_tst_balance_shoved_parts; part++) {
        const char* what = zox_tst_balance_shoved_names[part];
        const int sides = zox_tst_balance_shoved_sides / zox_tst_balance_shoved_step(part);
        for (int i = 0; i < zox_tst_balance_shoved_bodies; i++) {
            const zox_tst_loco_kind* kind = &zox_tst_loco_kinds[i];
            const zox_tst_balance_shoved_measure* m = &zox_tst_balance_shoved[part][i];
            zox_log("[tst] [metric] balance_shoved: %s, %s: of [%i] sides [%i] stumbled, [%i] fell, [%i] got up, [%i] steady after, [%.2f] seconds at most, [%.1f] steps each, tipped [%.2f] of its leg, its head [%.1f] degrees off level, its trunk and arms [%.1f] radians a second, its legs [%.0f], planted feet slid [%.1f]mm, after [%.1f]%% of its leg off their places",
                kind->name, what, sides, m->stumbled, m->fell, m->got_up, m->steady, m->longest, (float) m->steps / sides, m->tip, m->level, m->turned, m->legs, m->slid * 1000, m->off * 100);
            zox_tst_check(m->stumbled == sides, "%s, %s: only [%i] of [%i] sides were felt", kind->name, what, m->stumbled, sides);
            zox_tst_check(m->steady == sides, "%s, %s: steady and upright after [%i] of [%i] sides", kind->name, what, m->steady, sides);
            zox_tst_check(m->got_up == m->fell, "%s, %s: fell [%i] times, got up [%i]", kind->name, what, m->fell, m->got_up);
            zox_tst_check(m->off < 0.08f, "%s, %s: after, a foot is [%.1f]%% of its leg from its place", kind->name, what, m->off * 100);
            zox_tst_check(m->turned < zox_tst_balance_shoved_turn_most, "%s, %s: its trunk or arms jumped, [%.1f] radians a second", kind->name, what, m->turned);
            zox_tst_check(part == zox_tst_balance_shoved_a_hard || m->legs < zox_tst_balance_shoved_legs_most, "%s, %s: a leg jumped, [%.0f] radians a second", kind->name, what, m->legs);
            if (part == zox_tst_balance_shoved_a_hard && kind->legs) {
                zox_tst_check(m->fell == sides, "%s, %s: fell from [%i] of [%i] sides", kind->name, what, m->fell, sides);
                zox_tst_check(m->astray < 0.3f, "%s, %s: went over [%.2f] off the push's way", kind->name, what, m->astray);
            } else if (part != zox_tst_balance_shoved_a_hard && part != zox_tst_balance_shoved_two_hits) {
                zox_tst_check(!m->fell, "%s, %s: fell from [%i] sides", kind->name, what, m->fell);
            } else if (!kind->legs) {
                zox_tst_check(!m->fell, "%s, %s: fell with no legs", kind->name, what);
            }
        }
    }
}

void zox_tsts_balance_shoved(void) {
    zox_tst_add("balance_shoved", zox_tst_balance_shoved_ready, zox_tst_balance_shoved_check, 10);
    zox_tst_set_manual("balance_shoved");
    zox_tst_set_setup("balance_shoved", NULL, 1);
}
