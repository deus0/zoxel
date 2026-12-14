// tst: terrain_tipping, turned bodies tip and settle on the terrain by their contacts (collision_respond) and stand by
//  their balance (balance3_system), doc/design/physics.md Rotations
//  - its own terrain (frame.c), one chunk (x 0 to 8, z 0 to 8), the floor's top at y 2
//  - bodies spin (Omega3D, Alpha3D) and are Frictioned, 3s at a fixed 60fps (10 and 30fps in _10fps and _30fps):
//      cube: a 0.5 cube dropped from half a metre, turned 30 degrees about z: lands on a corner, settles on a face
//      tall over: 0.4 x 1 x 0.4 on the floor turned 40 degrees about x (past its tipping point, 22): falls over
//      tall back: the same turned 10 degrees (short of it): rocks back onto its base
//      balanced: the same turned 40 degrees, Balanced: rights itself and stands
//  - run: bash bsh/tst.sh terrain_tipping

#define zox_tst_tt_seconds 3.0
#define zox_tst_tt_count 4

typedef struct {
    zox_tst_tc_body body;
    float3 axis;        // turned about, by angle degrees
    float angle;
    byte balanced;
    float up_min;       // its up along world up at the end: at least
    float up_max;       //  and at most
} zox_tst_tt_body;

zox_tst_clock zox_tst_tt_clock;
byte zox_tst_tt_spawned = 0;
entity zox_tst_tt_entities[zox_tst_tt_count];
zox_tst_tt_body zox_tst_tt_bodies[zox_tst_tt_count] = {
    { { "cube", { 1, 2.9f, 2 }, { 0 }, 1, { 0 }, { 0.25f, 0.25f, 0.25f } }, { 0, 0, 1 }, 30, 0, 0.995f, 1 },
    { { "tall over", { 3, 2.6f, 2 }, { 0 }, 1, { 0 }, { 0.2f, 0.5f, 0.2f } }, { 1, 0, 0 }, 40, 0, -0.1f, 0.1f },
    { { "tall back", { 5, 2.6f, 2 }, { 0 }, 1, { 0 }, { 0.2f, 0.5f, 0.2f } }, { 1, 0, 0 }, 10, 0, 0.995f, 1 },
    { { "balanced", { 7, 2.6f, 2 }, { 0 }, 1, { 0 }, { 0.2f, 0.5f, 0.2f } }, { 1, 0, 0 }, 40, 1, 0.995f, 1 },
};

static inline byte zox_tst_tt_is_solid(const int3 block) {
    return block.y < 4;
}

// how far its most upright axis is along world up (1: on a face, 0: on its side for the tall ones' own up)
static inline float zox_tst_tt_up(ecs* world, const entity e, const byte own_up) {
    const float4 rotation = zox_getv(e, Rotation3D);
    if (own_up) {
        return float3_dot(float4_rotate_float3(rotation, (float3) { 0, 1, 0 }), (float3) { 0, 1, 0 });
    }
    float best = 0;
    for (int i = 0; i < 3; i++) {
        const float3 axis = { i == 0, i == 1, i == 2 };
        best = float_max(best, fabsf(float3_dot(float4_rotate_float3(rotation, axis), (float3) { 0, 1, 0 })));
    }
    return best;
}

byte zox_tst_terrain_tipping_ready(ecs* world) {
    zox_tst_waiting = "bodies to tip and settle";
    if (!zox_tst_tt_spawned) {
        if (!zox_tst_clock_prepare(&zox_tst_tt_clock, zox_tst_physics_dt)) {
            return 0;
        }
        zox_tst_tt_spawned = 1;
        const int3 chunks[] = { { 0, 0, 0 } };
        const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_tt_is_solid);
        for (int i = 0; i < zox_tst_tt_count; i++) {
            const zox_tst_tt_body* b = &zox_tst_tt_bodies[i];
            const entity e = zox_tst_tc_spawn_body(world, terrain, &b->body);
            zox_set(e, Rotation3D, { quaternion_from_axis_angle(b->axis, b->angle * degreesToRadians) });
            zox_set(e, Omega3D, { float3_zero });
            zox_set(e, Alpha3D, { float3_zero });
            if (b->balanced) {
                zox_add(e, Balanced);
            }
            zox_tst_tt_entities[i] = e;
        }
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_tt_clock);
    return zox_tst_physics_done(zox_tst_tt_clock.time, zox_tst_tt_seconds);
}

void zox_tst_terrain_tipping_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_tt_clock, "terrain_tipping");
    for (int i = 0; i < zox_tst_tt_count; i++) {
        const zox_tst_tt_body* b = &zox_tst_tt_bodies[i];
        const entity e = zox_tst_tt_entities[i];
        const float3 p = zox_getv(e, Position3D);
        const float3 omega = zox_getv(e, Omega3D);
        const float up = zox_tst_tt_up(world, e, i != 0);
        zox_log("[tst] [%s] at [%.3f %.3f %.3f], up [%.3f], spin [%.3f %.3f %.3f]", b->body.label, p.x, p.y, p.z, up, omega.x, omega.y, omega.z);
        zox_tst_check(zox_tst_float3_finite(p) && zox_tst_float3_finite(omega), "[%s] went NaN or infinite", b->body.label);
        zox_tst_check(up >= b->up_min && up <= b->up_max, "[%s] up along world up [%.3f], expected [%.3f to %.3f]",
            b->body.label, up, b->up_min, b->up_max);
        zox_tst_check(p.y > 2 && p.y < 2.6f, "[%s] not resting on the floor (y 2), its centre at [%.3f]", b->body.label, p.y);
        zox_tst_check(float3_length(omega) < 0.1f, "[%s] still spinning at [%.3f] radians a second", b->body.label,
            float3_length(omega));
    }
}
