// manual test: balance_steady, moving as it means to a body's never off balance, its head level and on what it looks at (sys/
//  balance.c, ik/sys/head_steady.c)
//  - balance_body.c's bodies on flat ground through a course, by pushes as a character's move gives: standing, walking,
//    running, a dead stop, walking as it turns, sideways, back; at 60, 30 and 15 frames a second
//  - standing it's not a hair off upright. It never stumbles over its own move. Its head's off level by less than a third of
//    what its chest leans, and never turns up or down fast
//  - one with something to look at (LookTarget) keeps its head on it all the way, turning, stopping, and as a hit lands
//  - run: bash bsh/tst.sh balance_steady
#define zox_tst_balance_steady_bodies 5
#define zox_tst_balance_steady_rates 3
#define zox_tst_balance_steady_looked 3         // the person's course again, looking at something: its rates
typedef struct {
    const char* name;
    float seconds;
    float3 velocity;    // its own space, +z ahead
    float turn;         // degrees a second
    byte hit;           // begins with one
} zox_tst_balance_steady_part;
static const zox_tst_balance_steady_part zox_tst_balance_steady_course[] = {
    { "stand", 0.7f, { 0, 0, 0 }, 0, 0 },
    { "walk", 1.2f, { 0, 0, 1.3f }, 0, 0 },
    { "run", 1.0f, { 0, 0, 2.6f }, 0, 0 },
    { "stop", 0.8f, { 0, 0, 0 }, 0, 0 },
    { "turn left", 1.0f, { 0, 0, 1.2f }, 60, 0 },
    { "turn right", 1.0f, { 0, 0, 1.2f }, -60, 0 },
    { "sideways", 1.0f, { 1.0f, 0, 0 }, 0, 0 },
    { "back", 1.0f, { 0, 0, -1.0f }, 0, 0 },
    { "stop again", 0.8f, { 0, 0, 0 }, 0, 0 },
    { "a hit", 1.0f, { 0, 0, 0 }, 0, 1 },
};
#define zox_tst_balance_steady_parts ((int) (sizeof(zox_tst_balance_steady_course) / sizeof(*zox_tst_balance_steady_course)))

typedef struct {
    int stumbled;       // frames off balance it wasn't hit for
    const char* where;
    float sway;         // degrees off upright, standing
    float leaned;       // its chest's most, degrees
    float level;        // its head's most
    float nodded;       // the fastest its head's level changed, degrees a second
    float gaze;         // the most it looked off its target, degrees
    float legs;         // the fastest a leg turned, radians a second
    float slid, walked;
} zox_tst_balance_steady_measure;
static zox_tst_balance_steady_measure zox_tst_balance_steady[zox_tst_balance_steady_rates][zox_tst_balance_steady_bodies], zox_tst_balance_steady_look[zox_tst_balance_steady_looked];

static void zox_tst_balance_steady_run(ecs* world, const int* kinds, int count, float dt, entity target, zox_tst_balance_steady_measure* measures) {
    float yaw = 0, last[zox_tst_balance_steady_bodies] = { 0 };
    zox_tst_balance_begin(world, kinds, count, dt);
    if (target) {
        zox_setv(zox_tst_balance[0].body.skeleton, LookTarget, target);
        for (int f = 0; f * dt < 1; f++) {
            zox_tst_balance_run(world, count, dt);
        }
    }
    for (int p = 0; p < zox_tst_balance_steady_parts; p++) {
        const zox_tst_balance_steady_part* part = &zox_tst_balance_steady_course[p];
        for (int f = 0; f * dt < part->seconds; f++) {
            yaw += part->turn * degrees_to_radians * dt;
            for (int i = 0; i < count; i++) {
                const zox_tst_balance_body* b = &zox_tst_balance[i];
                const float4 rotation = quaternion_from_axis_angle(float3_up, yaw);
                if (part->turn) {
                    zox_setv(b->body.owner, Rotation3D, rotation);
                }
                if (part->hit && !f) {
                    zox_tst_balance_kick(world, b, (float3) { 2.5f, 0, 0 }, dt);
                } else {
                    // each as fast as its legs are long, crouched slower
                    const float share = sqrtf(b->leg / 0.41f) * (zox_tst_loco_kinds[b->kind].crouch ? 0.45f : 1);
                    zox_tst_balance_walk(&zox_tst_balance[i], float4_rotate_float3(rotation, float3_scale(part->velocity, share)));
                }
            }
            zox_tst_balance_run(world, count, dt);
            for (int i = 0; i < count; i++) {
                const zox_tst_balance_body* b = &zox_tst_balance[i];
                zox_tst_balance_steady_measure* m = &measures[i];
                const float level = zox_tst_balance_tilt(zox_getv(b->head, Rotation3D));
                if (target) {
                    const float3 to = float3_normalize(float3_sub(look_point(world, target), zox_getv(b->head, Position3D)));
                    const float3 face = float4_rotate_float3(zox_getv(b->head, Rotation3D), float3_forward);
                    m->gaze = fmaxf(m->gaze, acosf(fminf(1, float3_dot(to, face))) * radians_to_degrees);
                }
                if (part->hit) {
                    continue;
                }
                if (zox_tst_balance_of(world, b)->state) {
                    m->stumbled++;
                    m->where = m->where ? m->where : part->name;
                }
                if (!p) {
                    m->sway = fmaxf(m->sway, fmaxf(level, zox_tst_balance_tilt(zox_getv(b->body.chest, Rotation3D))));
                }
                m->leaned = fmaxf(m->leaned, zox_tst_balance_tilt(zox_getv(b->body.chest, Rotation3D)));
                m->level = fmaxf(m->level, level);
                m->nodded = fmaxf(m->nodded, fabsf(level - last[i]) / dt);
                m->walked += float3_length(zox_getv(b->body.owner, Velocity3D)) * dt;
                m->slid = b->slid;
                m->legs = b->legs;
                last[i] = level;
            }
        }
    }
    zox_tst_balance_end(world, count);
}

static byte zox_tst_balance_steady_ready(ecs* world) {
    const int kinds[zox_tst_balance_steady_bodies] = { 0, 1, 2, 3, 4 };
    const float dts[zox_tst_balance_steady_rates] = { 1.0f / 60, 1.0f / 30, 1.0f / 15 };
    const entity target = zox_new();
    zox_setv(target, Position3D, ((float3) { 2, 1.5f, 14 }));
    for (int rate = 0; rate < zox_tst_balance_steady_rates; rate++) {
        zox_tst_balance_steady_run(world, kinds, zox_tst_balance_steady_bodies, dts[rate], 0, zox_tst_balance_steady[rate]);
        zox_tst_balance_steady_run(world, kinds, 1, dts[rate], target, &zox_tst_balance_steady_look[rate]);
    }
    zox_delete(target);
    return 1;
}

static void zox_tst_balance_steady_check(ecs* world) {
    (void) world;
    const int rates[zox_tst_balance_steady_rates] = { 60, 30, 15 };
    for (int rate = 0; rate < zox_tst_balance_steady_rates; rate++) {
        for (int i = 0; i < zox_tst_balance_steady_bodies; i++) {
            const zox_tst_balance_steady_measure* m = &zox_tst_balance_steady[rate][i];
            const char* name = zox_tst_loco_kinds[i].name;
            zox_log("[tst] [metric] balance_steady: %s at [%i] a second: standing [%.2f] degrees off upright, moving its chest leaned [%.1f], its head [%.1f] off level, nodding [%.0f] degrees a second at most, its legs [%.0f] radians a second, planted feet slid [%.1f]mm in [%.1f]m",
                name, rates[rate], m->sway, m->leaned, m->level, m->nodded, m->legs, m->slid * 1000, m->walked);
            zox_tst_check(!m->stumbled, "%s at [%i]: off balance [%i] frames by its own move, first at %s", name, rates[rate], m->stumbled, m->where ? m->where : "");
            zox_tst_check(m->sway < 0.5f, "%s at [%i]: [%.2f] degrees off upright standing", name, rates[rate], m->sway);
            zox_tst_check(m->leaned > 2, "%s at [%i]: its chest never leaned, nothing to keep level through [%.1f]", name, rates[rate], m->leaned);
            zox_tst_check(m->level < m->leaned / 3, "%s at [%i]: its head's [%.1f] degrees off level, its chest [%.1f]", name, rates[rate], m->level, m->leaned);
            zox_tst_check(m->nodded < 60, "%s at [%i]: its head nods [%.0f] degrees a second", name, rates[rate], m->nodded);
        }
        const float gaze = zox_tst_balance_steady_look[rate].gaze;
        zox_log("[tst] [metric] balance_steady: at [%i] a second its look's [%.1f] degrees off its target at most, turning, stopping and hit", rates[rate], gaze);
        zox_tst_check(gaze < 5, "at [%i] a second its look is [%.1f] degrees off its target", rates[rate], gaze);
    }
}

void zox_tsts_balance_steady(void) {
    zox_tst_add("balance_steady", zox_tst_balance_steady_ready, zox_tst_balance_steady_check, 10);
    zox_tst_set_manual("balance_steady");
    zox_tst_set_setup("balance_steady", NULL, 1);
}
