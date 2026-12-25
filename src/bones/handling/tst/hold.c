// manual test: handling_hold, boxes of any size a body can lift are picked up, carried and let go (bones/handling)
//  - from the floor ahead of it: 8cm to 50cm across, light to as heavy as it carries: its hands get round it, it's off the
//    floor and level; its palms stay within 1cm of where they hold it, no arm through it, as it stands, walks, turns and
//    crouches; it never falls nor stumbles half a second
//  - knocked as it's held, it comes back into place, still held
//  - let go walking, it goes on at its speed and falls; its hands go after it and down
//  - run: bash bsh/tst.sh handling_hold
#define zox_tst_hold_sizes 5
static const struct { float3 half; float mass; } zox_tst_hold_things[zox_tst_hold_sizes] = {
    { { 0.04f, 0.04f, 0.04f }, 0.5f }, { { 0.1f, 0.1f, 0.1f }, 3 }, { { 0.15f, 0.12f, 0.1f }, 8 }, { { 0.25f, 0.1f, 0.08f }, 6 }, { { 0.12f, 0.2f, 0.12f }, 14 } };
typedef struct {
    zox_tst_handle_measure all;
    float height;           // off the floor, carried
    float tilt;
    float wander;           // the most it moved about on its body, walking and turning
    float knocked, back;
    float before, after;    // metres a second along, let go and a frame later
    float landed;           // its height after
} zox_tst_hold_measure;
static zox_tst_hold_measure zox_tst_hold[zox_tst_hold_sizes];

static float3 zox_tst_hold_place(ecs* world) {
    const entity owner = zox_tst_balance[0].body.owner;
    return float4_rotate_float3(quaternion_inverse(zox_getv(owner, Rotation3D)),
        float3_sub(zox_getv(zox_tst_handle_box, Position3D), zox_getv(owner, Position3D)));
}

static byte zox_tst_hold_ready(ecs* world) {
    for (int i = 0; i < zox_tst_hold_sizes; i++) {
        zox_tst_hold_measure* m = &zox_tst_hold[i];
        const float3 half = zox_tst_hold_things[i].half;
        zox_tst_balance_body* b = zox_tst_handle_begin(world, 0, 2, (float3) { 0, half.y, 0.14f + half.z + 0.04f }, half, zox_tst_hold_things[i].mass);
        const entity owner = b->body.owner;
        body_hold(world, owner, zox_tst_handle_box);
        zox_tst_handle_run(world, 2.2f, float3_zero);
        m->height = zox_getv(zox_tst_handle_box, Position3D).y - half.y;
        m->tilt = zox_tst_loose_tilt(world, zox_tst_handle_box);
        const float3 held = zox_tst_hold_place(world);
        for (int part = 0; part < 4; part++) {
            const float turn = part == 1 ? 1.2f : part == 2 ? -1.2f : 0;
            zox_setv(b->body.skeleton, CrouchState, part == 3);
            for (int f = 0; f < 45; f++) {
                zox_setv(owner, Rotation3D, quaternion_rotate(quaternion_from_axis_angle(float3_up, turn * zox_tst_handle_dt), zox_getv(owner, Rotation3D)));
                zox_tst_handle_run(world, zox_tst_handle_dt, (float3) { 0, 0, part == 3 ? 0.5f : 1.1f });
                m->wander = part < 3 ? fmaxf(m->wander, float3_distance(zox_tst_hold_place(world), held)) : m->wander;
            }
        }
        zox_setv(b->body.skeleton, CrouchState, 0);
        zox_tst_handle_run(world, 0.8f, float3_zero);
        const float3 rests = zox_tst_hold_place(world);
        Velocity3D* v = zox_getm(zox_tst_handle_box, Velocity3D);
        v->value = float3_add(v->value, (float3) { 1.5f, 0, 0 });
        for (int f = 0; f < 60; f++) {
            zox_tst_handle_run(world, zox_tst_handle_dt, float3_zero);
            m->back = float3_distance(zox_tst_hold_place(world), rests);
            m->knocked = fmaxf(m->knocked, m->back);
        }
        zox_tst_handle_run(world, 0.7f, (float3) { 0, 0, 1.3f });
        m->all = zox_tst_handle;
        m->before = zox_getv(zox_tst_handle_box, Velocity3D).z;
        body_let_go(world, owner);
        zox_tst_handle_run(world, zox_tst_handle_dt * 2, (float3) { 0, 0, 1.3f });
        m->after = zox_getv(zox_tst_handle_box, Velocity3D).z;
        zox_tst_handle_run(world, 1.2f, float3_zero);
        m->landed = zox_getv(zox_tst_handle_box, Position3D).y;
        m->all.fell = zox_tst_handle.fell;
        zox_tst_handle_end(world);
    }
    return 1;
}

static void zox_tst_hold_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_hold_sizes; i++) {
        const zox_tst_hold_measure* m = &zox_tst_hold[i];
        zox_log("[tst] [metric] handling_hold [%i] [%.1f]kg: held in [%.2f]s, [%.2f] up, tipped [%.1f], palms off [%.4f], arms in [%.4f], wandered [%.3f], knocked [%.3f] back to [%.4f], let go [%.2f] to [%.2f], leaned [%.1f], bent [%.2f], stumbled [%i], lost [%i]",
            i, zox_tst_hold_things[i].mass, m->all.first / 60.0f, m->height, m->tilt, m->all.off, m->all.in, m->wander, m->knocked, m->back, m->before, m->after, m->all.lean, m->all.bent, m->all.stumbled, m->all.lost);
        zox_tst_check(m->all.first && m->height > 0.15f, "[%i] it isn't picked up, [%.2f] off the floor", i, m->height);
        zox_tst_check(m->tilt < 6, "[%i] it's held tipped [%.1f] degrees", i, m->tilt);
        zox_tst_check(m->all.off < 0.01f, "[%i] a palm was [%.4f] off where it holds it", i, m->all.off);
        zox_tst_check(m->all.in < 0.025f, "[%i] an arm was [%.4f] in it", i, m->all.in);
        zox_tst_check(!m->all.lost, "[%i] its hands came off it [%i] frames", i, m->all.lost);
        zox_tst_check(m->wander < 0.1f, "[%i] walked with it wandered [%.3f]", i, m->wander);
        zox_tst_check(m->knocked > 0.01f && m->back < 0.02f, "[%i] knocked [%.3f] it's [%.4f] off after", i, m->knocked, m->back);
        zox_tst_check(m->before > 0.7f && fabsf(m->after - m->before) < 0.25f, "[%i] let go it went from [%.2f] to [%.2f]", i, m->before, m->after);
        zox_tst_check(!m->all.fell && m->all.stumbled < 30, "[%i] it stumbled [%i] frames, fell [%i]", i, m->all.stumbled, m->all.fell);
        zox_tst_check(m->landed < 0.3f, "[%i] let go it didn't fall, [%.2f] up", i, m->landed);
    }
    zox_tst_check(zox_tst_hold[4].all.lean > zox_tst_hold[0].all.lean + 2, "the heavy one didn't lean it more: [%.1f] and [%.1f]", zox_tst_hold[4].all.lean, zox_tst_hold[0].all.lean);
}

static void zox_tsts_handling_hold(void) {
    zox_tst_add("handling_hold", zox_tst_hold_ready, zox_tst_hold_check, 10);
    zox_tst_set_manual("handling_hold");
    zox_tst_set_setup("handling_hold", NULL, 1);
}
