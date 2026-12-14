// tst: terrain_stairs, a body as big as a character (0.4 x 0.984 x 0.4) walks up stairs (zox_block_stairs, stepped a
//  whole block up onto, intersect2.c's collision_unblock), not up a solid step a block high, pushed as the player's
//  controls push (a force up to a top speed, Frictioned), terrain collisions only
//  - its own terrain (frame.c), a chunk (x 0 to 8, z 0 to 8), the floor's top at y 2:
//      - stairs: four, a block up and on each (x 4 to 6, y 2 to 4, z 0 to 4), a landing at y 4 after them (x 6 to 8)
//      - step: a solid block a block high (x 4 to 8, y 2 to 2.5, z 4.5 to 8), no jumping
//  - 5s at a fixed 60fps (10 and 30fps in the _10fps and _30fps variants), gravity on, and turned with gravity +x
//  - run: bash bsh/tst.sh terrain_stairs

#define zox_tst_ts_seconds 5.0
#define zox_tst_ts_count 2
#define zox_tst_ts_half_y 0.4922f

zox_tst_clock zox_tst_ts_clock;
byte zox_tst_ts_spawned = 0;
entity zox_tst_ts_entities[zox_tst_ts_count];
zox_tst_tc_body zox_tst_ts_bodies[zox_tst_ts_count] = {
    { "stairs", { 2, 2.6f, 1.75f }, { 0, 0, 0 }, 1, { 19, 0, 0 }, { 0.2f, zox_tst_ts_half_y, 0.2f }, 1.4f, 0, 0, 7 },
    { "step", { 2, 2.6f, 6.25f }, { 0, 0, 0 }, 1, { 19, 0, 0 }, { 0.2f, zox_tst_ts_half_y, 0.2f }, 1.4f, 0, 0, 7 },
};

static inline byte zox_tst_ts_is_solid(const int3 block) {
    if (block.y < 4) {
        return 1;  // floor
    }
    if (block.z <= 7) {
        const int step = block.x - 8;   // the stairs, x 8 to 11, then the landing
        if (step >= 0 && step < 4 && block.y == 4 + step) {
            return 2;
        }
        return block.x >= 12 && block.y <= 7;
    }
    return block.z >= 9 && block.x >= 8 && block.y == 4;   // the solid step
}

byte zox_tst_terrain_stairs_ready(ecs* world) {
    zox_tst_waiting = "bodies to walk up the stairs";
    if (!zox_tst_ts_spawned) {
        if (!zox_tst_clock_prepare(&zox_tst_ts_clock, zox_tst_physics_dt)) {
            return 0;
        }
        zox_tst_ts_spawned = 1;
        const int3 chunks[] = { { 0, 0, 0 } };
        const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_ts_is_solid);
        for (int i = 0; i < zox_tst_ts_count; i++) {
            zox_tst_ts_entities[i] = zox_tst_tc_spawn_body(world, terrain, &zox_tst_ts_bodies[i]);
        }
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_ts_clock);
    for (int i = 0; i < zox_tst_ts_count; i++) {
        zox_tst_tc_control(world, zox_tst_ts_entities[i], &zox_tst_ts_bodies[i], (float) zox_tst_ts_clock.dt);
    }
    return zox_tst_physics_done(zox_tst_ts_clock.time, zox_tst_ts_seconds);
}

void zox_tst_terrain_stairs_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_ts_clock, "terrain_stairs");
    zox_log("[tst] terrain_stairs with [%s]", zox_tst_tc_frames[zox_tst_tc_frame_index].name);
    const float3 up = zox_tst_tc_local(zox_getv(zox_tst_ts_entities[0], Position3D));
    const float3 stopped = zox_tst_tc_local(zox_getv(zox_tst_ts_entities[1], Position3D));
    zox_log("[tst] [metric] terrain_stairs: up the stairs at [%.3f %.3f %.3f], at the step [%.3f %.3f %.3f]",
        up.x, up.y, up.z, stopped.x, stopped.y, stopped.z);
    zox_tst_check(zox_tst_float3_finite(up) && zox_tst_float3_finite(stopped), "a body went NaN or infinite");
    zox_tst_check(up.x > 6.2f && fabsf(up.y - zox_tst_ts_half_y - 4) < 0.02f,
        "it didn't walk up the stairs onto the landing (x past 6.2, feet at 4): at x [%.3f], feet [%.3f]",
        up.x, up.y - zox_tst_ts_half_y);
    zox_tst_check(stopped.x < 4 && fabsf(stopped.y - zox_tst_ts_half_y - 2) < 0.02f,
        "it walked up a solid step a block high: at x [%.3f], feet [%.3f]", stopped.x, stopped.y - zox_tst_ts_half_y);
}
