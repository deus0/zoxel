// tst: particle2_emit, an emitter lets out its ring of particles round where it stands, and stays there (physics2 bounds bodies to
//  the middle of the world, it is no body)
//  - run: bash bsh/tst.sh particle2_emit
static const float2 zox_tst_p2e_at = { 20, 10 };   // past its ring's own size
static int zox_tst_p2e_stage;
static entity zox_tst_p2e_emitter;
static int zox_tst_p2e_stopped;

static byte zox_tst_particle2_emit_ready(ecs* world) {
    if (zox_tst_p2e_stage == 0) {
        zox_tst_p2e_emitter = spawn_particle2D_emitter(world, 0, 1, (float2) { 8, 4 }, ((color) { 255, 0, 0, 255 }), 1, 0);
        zox_setv(zox_tst_p2e_emitter, Position2, zox_tst_p2e_at);
    } else if (zox_tst_p2e_stage == 1) {
        entity particles[8];
        const uint count = zox_get_children(world, zox_tst_p2e_emitter, particles, 8);
        if (count < 2) {
            return 0;
        }
        if (zox_getv(particles[0], DestroyInTime) == 0 || zox_getv(particles[1], DestroyInTime) == 0) {
            return 0;
        }
        const float2 a = zox_getv(particles[0], Position2), b = zox_getv(particles[1], Position2);
        const float2 emitter_bounds = zox_getv(zox_tst_p2e_emitter, ParticleRing);
        zox_tst_check(!float2_equals(a, b), "particles (%.2f, %.2f) and (%.2f, %.2f); emitter bounds (%.2f, %.2f), index %u", a.x, a.y, b.x, b.y, emitter_bounds.x, emitter_bounds.y, zox_getv(zox_tst_p2e_emitter, ParticleEmitIndex));
        zox_tst_check(!float2_equals(a, zox_tst_p2e_at) && !float2_equals(b, zox_tst_p2e_at),
            "a particle spawned at the emitter's origin instead of its ring");
        zox_tst_check(zox_getv(particles[0], DestroyInTime) > 0 && zox_getv(particles[0], Torque2D) != 0,
            "the emitted particle has no lifetime or spin");
        zox_tst_check(zox_has(particles[0], FillColor) && color_equals(zox_getv(particles[0], FillColor),
            ((color) { 255, 0, 0, 255 })), "the emitted particle's fill did not take the emitter's tint");
        zox_setv(zox_tst_p2e_emitter, ParticleEmitRate, 0);
    } else {
        const int count = zox_get_children_count(world, zox_tst_p2e_emitter);
        zox_tst_check(count == 2, "a stopped 2D emitter kept emitting (%i particles)", count);
        const float2 at = zox_getv(zox_tst_p2e_emitter, Position2);
        zox_tst_check(float2_equals(at, zox_tst_p2e_at), "the emitter moved to (%.2f, %.2f)", at.x, at.y);
        zox_tst_p2e_stopped = 1;
        return 1;
    }
    zox_tst_p2e_stage++;
    return 0;
}

static void zox_tst_particle2_emit_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_p2e_stopped, "the 2D emitter test did not reach its stopped frame");
    zox_delete(zox_tst_p2e_emitter);
}

void zox_tsts_particle2_emit(ecs* world) {
    (void) world;
    zox_tst_add("particle2_emit", zox_tst_particle2_emit_ready, zox_tst_particle2_emit_check, 10);
    zox_tst_set_setup("particle2_emit", NULL, 1);
}
