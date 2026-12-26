// tst: push_lands, a push on a body from another entity's system (a skeleton's balance, a player's controls, a hit) moves it the
//  same frame, once
//  - pushers walk their own entities in zoxp_update and push the body they're linked to, the last ones slow, each at a body
//    another worker steps: its step waits for every push (zoxp_physics_sync), or it's a frame late, or lost as the step zeroes it
//  - each body goes just as fast as the pushes so far, every frame
//  - run: bash bsh/tst.sh push_lands (zox_cores=<n>: that many workers)
zoxc_entity(TstPushes);     // the body it pushes
#define zox_tst_pushes_count 64
#define zox_tst_pushes_frames 20
#define zox_tst_pushes_push 6.0f
static entity zox_tst_pushes_bodies[zox_tst_pushes_count], zox_tst_pushes_by[zox_tst_pushes_count];
static int zox_tst_pushes_frame, zox_tst_pushes_wrong;

void tst_push_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TstPushes);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TstPushes, body);
        const double begin = get_time_ms(), slow = e == zox_tst_pushes_by[zox_tst_pushes_count - 1] ? 2 : 0;
        while (get_time_ms() - begin < slow) { }
        zox_getm(body->value, Acceleration3D)->value.x += zox_tst_pushes_push;
    }
    zox_sys_on_end();
} zoxd_system(tst_push_system);

static byte zox_tst_pushes_ready(ecs* world) {
    if (!zox_tst_pushes_frame) {
        zox_tst_step(1.0 / 60);
        if (fabs(zox_delta_time - 1.0 / 60) > 1e-9) {
            return 0;
        }
        for (int i = 0; i < zox_tst_pushes_count; i++) {
            const entity e = zox_tst_pushes_bodies[i] = zox_new();
            zox_setv(e, Position3D, float3_zero);
            zox_setv(e, Velocity3D, float3_zero);
            zox_setv(e, Acceleration3D, float3_zero);
        }
        for (int i = 0; i < zox_tst_pushes_count; i++) {
            zox_tst_pushes_by[i] = zox_new();
            zox_setv(zox_tst_pushes_by[i], TstPushes, zox_tst_pushes_bodies[zox_tst_pushes_count - 1 - i]);
        }
        zox_tst_pushes_frame = 1;
        return 0;
    }
    const float goes = zox_tst_pushes_frame * zox_tst_pushes_push / 60;
    for (int i = 0; i < zox_tst_pushes_count; i++) {
        zox_tst_pushes_wrong += fabsf(zox_getv(zox_tst_pushes_bodies[i], Velocity3D).x - goes) > 0.001f;
    }
    zox_tst_progress(zox_tst_pushes_frame);
    return zox_tst_pushes_frame++ >= zox_tst_pushes_frames;
}

static void zox_tst_pushes_check(ecs* world) {
    zox_tst_check(zox_tst_merged_between(world, "tst_push_system", "acceleration3_system"), "a body steps as it's pushed");
    zox_tst_check(!zox_tst_pushes_wrong, "[%i] times of [%i] a body didn't go as it was pushed that frame", zox_tst_pushes_wrong,
        zox_tst_pushes_count * zox_tst_pushes_frames);
    for (int i = 0; i < zox_tst_pushes_count; i++) {
        zox_delete(zox_tst_pushes_by[i]);
        zox_delete(zox_tst_pushes_bodies[i]);
    }
}

static void zox_tsts_pushes(ecs* world) {
    zoxd_entity(TstPushes);
    zox_system(
        tst_push_system,
        zoxp_update,
        [in] physics.TstPushes
    );
    zox_tst_add("push_lands", zox_tst_pushes_ready, zox_tst_pushes_check, 10);
    zox_tst_set_setup("push_lands", NULL, 1);
}
