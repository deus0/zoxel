// tst: particle_fade_fps, at a low fps (a fixed dt of 0.1s, the frame delta's cap) a particle's fade follows its life:
//  at half its life it's still half seen, not faded early (by the wall clock), and it's gone at its end
static zox_tst_clock zox_tst_particle_fade_clock;
static entity zox_tst_particle_fade = 0;
static float zox_tst_particle_fade_half = -1;
static int zox_tst_particle_fade_end = 0;

static byte zox_tst_particle_fade_fps_ready(ecs* world) {
    zox_tst_clock* clock = &zox_tst_particle_fade_clock;
    if (!zox_tst_particle_fade) {
        if (!zox_tst_particle_prefabs_ready(world) || !zox_tst_clock_prepare(clock, 0.1)) {
            return 0;
        }
        zox_tst_waiting = "the particle to fade over its life at 10fps";
        zox_tst_particle_fade = spawn_particle3(world, (float3) { 500, 500, 500 }, float3_zero, color_white);
        zox_setv(zox_tst_particle_fade, Gravity3D, float3_zero);
        zox_setv(zox_tst_particle_fade, DestroyInTime, 1);
        return 0;
    }
    zox_tst_clock_tick(clock);
    if (clock->frame == 5) {
        zox_tst_particle_fade_half = zox_valid(zox_tst_particle_fade) ? zox_getv(zox_tst_particle_fade, Alpha) : -1;
    }
    if (!zox_valid(zox_tst_particle_fade) && !zox_tst_particle_fade_end) {
        zox_tst_particle_fade_end = clock->frame;
    }
    return zox_tst_particle_fade_end || clock->frame >= 20;
}

static void zox_tst_particle_fade_fps_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_particle_fade_clock, "particle_fade_fps");
    zox_tst_check(zox_tst_particle_fade_half > 0.3f && zox_tst_particle_fade_half < 0.8f,
        "at half its life (frame 5 of 10) its alpha was [%.3f], not about half", zox_tst_particle_fade_half);
    zox_tst_check(zox_tst_particle_fade_end >= 10 && zox_tst_particle_fade_end <= 12,
        "its life of 10 frames ended at frame [%i]", zox_tst_particle_fade_end);
}
