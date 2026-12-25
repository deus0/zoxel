// manual test: loose_bodies, loose boxes push and are pushed as their masses have it (physics3/loose3)
//  - at 60, 30 and 15 frames a second, no game or terrain (scene.c)
//  - left alone, one lies still; three on top of each other stay so
//  - a body walks into boxes of 5 to 2000kg: the heavier, the less far it's pushed and the slower the body gets on; the
//    heaviest stays. Neither goes into the other by more than 2cm, or half a frame's walk if that's more (it steps by its speed
//    before and after), its box stays flat
//  - in the air two that hit keep their momentum between them, turning too
//  - one slides to a stop on its own
//  - run: bash bsh/tst.sh loose_bodies
#define zox_tst_loose_rates 3
#define zox_tst_loose_masses 5
static const float zox_tst_loose_fps[zox_tst_loose_rates] = { 60, 30, 15 };
static const float zox_tst_loose_mass[zox_tst_loose_masses] = { 5, 40, 120, 400, 2000 };
typedef struct {
    float drift;            // metres one left alone moved
    float stack;            // the most one of three moved off its place
    float pushed[zox_tst_loose_masses], walked[zox_tst_loose_masses];
    float in, tilt;         // the most a body was in a box, how far a box tipped
    float momentum;         // the share lost
    float slid, slides;     // how far one slid, its speed after
} zox_tst_loose_measure;
static zox_tst_loose_measure zox_tst_loose[zox_tst_loose_rates];

static void zox_tst_loose_lie(ecs* world, zox_tst_loose_measure* m, float dt) {
    entity e[4];
    float3 at[4];
    for (int i = 0; i < 4; i++) {
        at[i] = (float3) { i ? 5 : 0, 0.25f + (i > 1 ? (i - 1) * 0.5f : 0), 0 };
        e[i] = zox_tst_loose_box(world, at[i], float3_single(0.25f), 40 - 10.0f * i);
    }
    for (int f = 0; f * dt < 3; f++) {
        zox_tst_loose_run(world, e, 4, 1, dt);
    }
    m->drift = float3_distance(zox_getv(e[0], Position3D), at[0]);
    for (int i = 0; i < 4; i++) {
        m->stack = i ? fmaxf(m->stack, float3_distance(zox_getv(e[i], Position3D), at[i])) : 0;
        zox_delete(e[i]);
    }
}

static void zox_tst_loose_push_one(ecs* world, zox_tst_loose_measure* m, int i, float dt) {
    const entity box = zox_tst_loose_box(world, (float3) { 0, 0.3f, 1 }, float3_single(0.3f), zox_tst_loose_mass[i]);
    const entity body = zox_tst_loose_stander(world, (float3) { 0, 0.5f, 0 }, 60);
    for (int f = 0; f * dt < 3; f++) {
        zox_tst_loose_walk(world, body, (float3) { 0, 0, 1.3f }, dt);
        zox_tst_loose_run(world, &box, 1, 1, dt);
        m->in = fmaxf(m->in, 0.5f - (zox_getv(box, Position3D).z - zox_getv(body, Position3D).z));
        m->tilt = fmaxf(m->tilt, zox_tst_loose_tilt(world, box));
    }
    m->pushed[i] = zox_getv(box, Position3D).z - 1;
    m->walked[i] = zox_getv(body, Position3D).z;
    zox_delete(box);
    zox_delete(body);
}

// in the air, undamped: one hits another off its middle
static void zox_tst_loose_hit(ecs* world, zox_tst_loose_measure* m, float dt) {
    const entity e[2] = { zox_tst_loose_box(world, (float3) { 0, 5, 0 }, float3_single(0.25f), 10),
        zox_tst_loose_box(world, (float3) { 1, 5.2f, 0.1f }, float3_single(0.25f), 30) };
    for (byte i = 0; i < 2; i++) {
        zox_remove(e[i], Frictioned);
        zox_remove(e[i], Gravity3D);
    }
    zox_setv(e[0], Velocity3D, ((float3) { 3, 0, 0 }));
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    for (int f = 0; f * dt < 1; f++) {
        zox_run(world, zox_id(loose_near_system));
        zox_run(world, zox_id(loose3_system));
        zox_run(world, zox_id(acceleration3_system));
        zox_run(world, zox_id(spin3_system));
    }
    zox_delta_time = delta;
    const float3 left = float3_add(float3_scale(zox_getv(e[0], Velocity3D), 10), float3_scale(zox_getv(e[1], Velocity3D), 30));
    m->momentum = zox_getv(e[1], Velocity3D).x > 0.3f ? float3_distance(left, (float3) { 30, 0, 0 }) / 30 : 1;
    zox_delete(e[0]);
    zox_delete(e[1]);
}

static void zox_tst_loose_slide(ecs* world, zox_tst_loose_measure* m, float dt) {
    const entity e = zox_tst_loose_box(world, (float3) { 0, 0.25f, 0 }, float3_single(0.25f), 20);
    zox_setv(e, Velocity3D, ((float3) { 3, 0, 0 }));
    zox_setv(e, Grounded, ground_state_grounded);
    for (int f = 0; f * dt < 2; f++) {
        zox_tst_loose_run(world, &e, 1, 1, dt);
    }
    m->slid = zox_getv(e, Position3D).x;
    m->slides = float3_length(zox_getv(e, Velocity3D));
    zox_delete(e);
}

static byte zox_tst_loose_bodies_ready(ecs* world) {
    for (int r = 0; r < zox_tst_loose_rates; r++) {
        zox_tst_loose_measure* m = &zox_tst_loose[r];
        const float dt = 1 / zox_tst_loose_fps[r];
        zox_tst_loose_lie(world, m, dt);
        for (int i = 0; i < zox_tst_loose_masses; i++) {
            zox_tst_loose_push_one(world, m, i, dt);
        }
        zox_tst_loose_hit(world, m, dt);
        zox_tst_loose_slide(world, m, dt);
    }
    return 1;
}

static void zox_tst_loose_bodies_check(ecs* world) {
    (void) world;
    for (int r = 0; r < zox_tst_loose_rates; r++) {
        const zox_tst_loose_measure* m = &zox_tst_loose[r];
        const int fps = zox_tst_loose_fps[r];
        zox_log("[tst] [metric] loose_bodies [%i]fps: alone [%.4f], stacked [%.4f], in by [%.3f], tipped [%.1f], momentum lost [%.4f], slid [%.2f] to [%.3f]",
            fps, m->drift, m->stack, m->in, m->tilt, m->momentum, m->slid, m->slides);
        zox_log("[tst] [metric] loose_bodies [%i]fps: 5 40 120 400 2000kg pushed [%.2f %.2f %.2f %.2f %.2f], walked [%.2f %.2f %.2f %.2f %.2f]", fps,
            m->pushed[0], m->pushed[1], m->pushed[2], m->pushed[3], m->pushed[4], m->walked[0], m->walked[1], m->walked[2], m->walked[3], m->walked[4]);
        zox_tst_check(m->drift < 0.002f, "[%i]fps: left alone it moved [%.4f]", fps, m->drift);
        zox_tst_check(m->stack < fmaxf(0.02f, 0.6f / fps), "[%i]fps: stacked one moved [%.4f]", fps, m->stack);
        zox_tst_check(m->in < fmaxf(0.02f, 0.65f / fps), "[%i]fps: a body went [%.3f] into a box", fps, m->in);
        zox_tst_check(m->tilt < 5, "[%i]fps: a box tipped [%.1f]", fps, m->tilt);
        for (int i = 1; i < zox_tst_loose_masses; i++) {
            zox_tst_check(m->pushed[i] < m->pushed[i - 1] + 0.005f, "[%i]fps: [%.0f]kg was pushed [%.2f], further than a lighter one", fps, zox_tst_loose_mass[i], m->pushed[i]);
        }
        zox_tst_check(m->pushed[0] > 2, "[%i]fps: 5kg was only pushed [%.2f]", fps, m->pushed[0]);
        zox_tst_check(m->pushed[4] < 0.03f, "[%i]fps: 2000kg was pushed [%.2f]", fps, m->pushed[4]);
        zox_tst_check(m->momentum < 0.01f, "[%i]fps: a hit lost [%.4f] of its momentum", fps, m->momentum);
        zox_tst_check(m->slides < 0.01f && m->slid > 0.1f, "[%i]fps: slid [%.2f] it still goes [%.3f]", fps, m->slid, m->slides);
        zox_tst_check(fabsf(m->pushed[1] - zox_tst_loose[0].pushed[1]) < zox_tst_loose[0].pushed[1] * 0.2f, "[%i]fps: 40kg was pushed [%.2f], not [%.2f]", fps, m->pushed[1], zox_tst_loose[0].pushed[1]);
    }
}

static void zox_tsts_loose_bodies(void) {
    zox_tst_add("loose_bodies", zox_tst_loose_bodies_ready, zox_tst_loose_bodies_check, 10);
    zox_tst_set_manual("loose_bodies");
    zox_tst_set_setup("loose_bodies", NULL, 1);
}
