// manual test: loose_grips, a hold of a loose box is as strong as it's told, and its holder feels it (physics3/loose3/fun/grip.c)
//  - at 60, 30 and 15 frames a second, no game or terrain (scene.c)
//  - two hands on a box's sides lift it to their place: it gets there, level, by its weight in newtons; the holder gets
//    the same back
//  - walked with it keeps up; jerked away by a hit it comes back; let go it goes on as fast as it went
//  - too heavy, the hands pull as hard as they can, no more, and it stays on the floor
//  - a palm pushes and never pulls
//  - run: bash bsh/tst.sh loose_grips
typedef struct {
    float off, tilt;            // held still: metres off its place, degrees
    float weighs, back;         // newtons the hands gave, over its weight; its holder's push back over that
    float behind;               // walking, metres behind
    float knocked, returned;    // hit, how far it went and where it was a second later
    float before, after;        // metres a second as it's let go, and a frame later
    float strained, lifted;     // too heavy: the most newtons over the hands' strength, metres it rose
    float palm;                 // metres a second a palm pulled back gave
} zox_tst_loose_grip_measure;
static zox_tst_loose_grip_measure zox_tst_loose_grip[zox_tst_loose_rates];
#define zox_tst_loose_strength 200.0f

// its hands on its sides, wanted at a place ahead of the holder
static void zox_tst_loose_hands(ecs* world, entity body, entity box, float height) {
    const float3 at = zox_getv(body, Position3D);
    Grips3D grips = { 0 };
    for (byte i = 0; i < 2; i++) {
        const float side = i ? 0.25f : -0.25f;
        add_to_Grips3D(&grips, (grip3) { .body = box, .at = { side, 0, 0 }, .to = { at.x + side, height, at.z + 0.6f },
            .turn = quaternion_identity, .strength = zox_tst_loose_strength, .twist = 30 });
    }
    Grips3D* old = zox_getm(body, Grips3D);
    clone_Grips3D(old, &grips);
    dispose_Grips3D(&grips);
}

static float3 zox_tst_loose_force(ecs* world, entity body) {
    const Grips3D* grips = zox_get(body, Grips3D);
    return float3_add(grips->value[0].force, grips->value[1].force);
}

static void zox_tst_loose_carry(ecs* world, zox_tst_loose_grip_measure* m, float dt) {
    const entity box = zox_tst_loose_box(world, (float3) { 0, 0.25f, 0.7f }, float3_single(0.25f), 12);
    const entity body = zox_tst_loose_stander(world, (float3) { 0, 0.5f, 0 }, 60);
    zox_add(body, Grips3D);
    for (int f = 0; f * dt < 1.5f; f++) {
        zox_tst_loose_hands(world, body, box, 0.8f);
        zox_tst_loose_run(world, &box, 1, 1, dt);
    }
    const float3 at = zox_getv(box, Position3D);
    m->off = float3_distance(at, (float3) { 0, 0.8f, zox_getv(body, Position3D).z + 0.6f });
    m->tilt = zox_tst_loose_tilt(world, box);
    m->weighs = zox_tst_loose_force(world, body).y / (12 * 9.8f);
    // the holder's push back, before its own step takes it
    zox_tst_loose_hands(world, body, box, 0.8f);
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    zox_run(world, zox_id(loose_near_system));
    zox_run(world, zox_id(loose3_system));
    m->back = -zox_getv(body, Acceleration3D).y * physics3_body_step(world, body).g / dt * 60 / zox_tst_loose_force(world, body).y;
    zox_setv(body, Acceleration3D, float3_zero);
    zox_setv(box, Acceleration3D, float3_zero);
    zox_setv(box, Alpha3D, float3_zero);
    zox_delta_time = delta;
    for (int f = 0; f * dt < 1.5f; f++) {
        zox_tst_loose_walk(world, body, (float3) { 0, 0, 1.3f }, dt);
        zox_tst_loose_hands(world, body, box, 0.8f);
        zox_tst_loose_run(world, &box, 1, 1, dt);
    }
    m->behind = zox_getv(body, Position3D).z + 0.6f - zox_getv(box, Position3D).z;
    zox_getm(box, Velocity3D)->value.x += 3;
    for (int f = 0; f * dt < 1; f++) {
        zox_tst_loose_walk(world, body, (float3) { 0, 0, 1.3f }, dt);
        zox_tst_loose_hands(world, body, box, 0.8f);
        zox_tst_loose_run(world, &box, 1, 1, dt);
        const float gone = fabsf(zox_getv(box, Position3D).x - zox_getv(body, Position3D).x);
        m->knocked = fmaxf(m->knocked, gone);
        m->returned = gone;
    }
    m->before = zox_getv(box, Velocity3D).z;
    resize_Grips3D(zox_getm(body, Grips3D), 0);
    zox_tst_loose_run(world, &box, 1, 1, dt);
    m->after = zox_getv(box, Velocity3D).z;
    zox_delete(box);
    zox_delete(body);
}

static void zox_tst_loose_strain(ecs* world, zox_tst_loose_grip_measure* m, float dt) {
    const entity box = zox_tst_loose_box(world, (float3) { 0, 0.25f, 0.7f }, float3_single(0.25f), 300);
    const entity body = zox_tst_loose_stander(world, (float3) { 0, 0.5f, 0 }, 60);
    zox_add(body, Grips3D);
    for (int f = 0; f * dt < 1; f++) {
        zox_tst_loose_hands(world, body, box, 0.8f);
        zox_tst_loose_run(world, &box, 1, 1, dt);
        for (byte i = 0; i < 2; i++) {
            m->strained = fmaxf(m->strained, float3_length(zox_get(body, Grips3D)->value[i].force) / zox_tst_loose_strength);
        }
        m->lifted = fmaxf(m->lifted, zox_getv(box, Position3D).y - 0.25f);
    }
    // a palm on its front, wanted back from it: nothing
    Grips3D* grips = zox_getm(body, Grips3D);
    resize_Grips3D(grips, 1);
    zox_setv(box, Velocity3D, float3_zero);
    zox_setv(box, Mass, 5);
    const float3 middle = zox_getv(box, Position3D);
    grips->value[0].at = (float3) { 0, 0, -0.25f };
    grips->value[0].press = (float3) { 0, 0, 1 };
    grips->value[0].to = (float3) { middle.x, middle.y, middle.z - 0.6f };
    zox_tst_loose_run(world, &box, 1, 1, dt);
    m->palm = -zox_getv(box, Velocity3D).z;
    zox_delete(box);
    zox_delete(body);
}

static byte zox_tst_loose_grips_ready(ecs* world) {
    for (int r = 0; r < zox_tst_loose_rates; r++) {
        zox_tst_loose_carry(world, &zox_tst_loose_grip[r], 1 / zox_tst_loose_fps[r]);
        zox_tst_loose_strain(world, &zox_tst_loose_grip[r], 1 / zox_tst_loose_fps[r]);
    }
    return 1;
}

static void zox_tst_loose_grips_check(ecs* world) {
    (void) world;
    for (int r = 0; r < zox_tst_loose_rates; r++) {
        const zox_tst_loose_grip_measure* m = &zox_tst_loose_grip[r];
        const int fps = zox_tst_loose_fps[r];
        zox_log("[tst] [metric] loose_grips [%i]fps: held [%.4f] off, [%.2f] degrees, by [%.3f] of its weight, given back [%.3f]; walking [%.3f] behind; hit it went [%.3f], back to [%.4f]; let go [%.3f] to [%.3f]; too heavy [%.3f] of their strength, up [%.4f]",
            fps, m->off, m->tilt, m->weighs, m->back, m->behind, m->knocked, m->returned, m->before, m->after, m->strained, m->lifted);
        zox_tst_check(m->off < 0.04f && m->tilt < 1, "[%i]fps: held it's [%.4f] off its place, tipped [%.2f]", fps, m->off, m->tilt);
        zox_tst_check(fabsf(m->weighs - 1) < 0.05f, "[%i]fps: held by [%.3f] of its weight", fps, m->weighs);
        zox_tst_check(fabsf(m->back - 1) < 0.02f, "[%i]fps: its holder got [%.3f] of that back", fps, m->back);
        zox_tst_check(fabsf(m->behind) < 0.05f, "[%i]fps: walked with it's [%.3f] behind", fps, m->behind);
        zox_tst_check(m->knocked > 0.02f && m->returned < 0.02f, "[%i]fps: hit it went [%.3f], back to [%.4f]", fps, m->knocked, m->returned);
        zox_tst_check(m->before > 1 && fabsf(m->after - m->before) < 0.1f, "[%i]fps: let go it went from [%.3f] to [%.3f]", fps, m->before, m->after);
        zox_tst_check(m->strained < 1.001f && m->strained > 0.9f, "[%i]fps: too heavy, a hand gave [%.3f] of its strength", fps, m->strained);
        zox_tst_check(m->lifted < 0.01f, "[%i]fps: too heavy, it rose [%.4f]", fps, m->lifted);
        zox_tst_check(m->palm < 0.01f, "[%i]fps: a palm pulled, [%.3f] metres a second", fps, m->palm);
    }
}

static void zox_tsts_loose_grips(void) {
    zox_tst_add("loose_grips", zox_tst_loose_grips_ready, zox_tst_loose_grips_check, 10);
    zox_tst_set_manual("loose_grips");
    zox_tst_set_setup("loose_grips", NULL, 1);
}
