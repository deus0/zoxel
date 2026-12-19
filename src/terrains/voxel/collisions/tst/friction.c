// tst: terrain_friction, a block's grip (BlockFriction) under a body: two bodies slide along x at 4 m/s, Frictioned,
//  one on a strip of normal blocks, one on a strip of slippery ones (BlockFriction 0.15); the slippery one slides
//  further, its GroundFriction read from the block under it, the other's 1
//  - its own terrain (frame.c), a chunk, the floor's top at y 2: normal blocks z 0 to 4, slippery z 4 to 8
//  - 3s at a fixed 60fps, gravity on
//  - run: bash bsh/tst.sh terrain_friction

#define zox_tst_tf_seconds 3.0
#define zox_tst_tf_grip 0.15f
#define zox_tst_tf_slippery 3   // its voxel: after frame.c's solid (1) and stairs (2)

zox_tst_clock zox_tst_tf_clock;
byte zox_tst_tf_spawned = 0;
entity zox_tst_tf_entities[2];
const zox_tst_tc_body zox_tst_tf_bodies[2] = {
    { "normal", { 1, 2.52f, 1.75f }, { 4, 0, 0 }, 1 },
    { "slippery", { 1, 2.52f, 6.25f }, { 4, 0, 0 }, 1 },
};

static inline byte zox_tst_tf_is_solid(const int3 block) {
    return block.y >= 4 ? 0 : block.z >= 8 ? zox_tst_tf_slippery : 1;
}

byte zox_tst_terrain_friction_ready(ecs* world) {
    zox_tst_waiting = "bodies to slide to a stop";
    if (!zox_tst_tf_spawned) {
        if (!zox_tst_clock_prepare(&zox_tst_tf_clock, zox_tst_physics_dt)) {
            return 0;
        }
        zox_tst_tf_spawned = 1;
        const int3 chunks[] = { { 0, 0, 0 } };
        const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_tf_is_solid);
        const entity slippery = zox_new();
        zox_set(slippery, BlockCollider, { zox_block_solid });
        zox_set(slippery, BlockFriction, { zox_tst_tf_grip });
        add_to_BlockLinks(zox_getm(zox_get_link(world, terrain, RealmLink), BlockLinks), slippery);
        for (int i = 0; i < 2; i++) {
            zox_tst_tf_entities[i] = zox_tst_tc_spawn_body(world, terrain, &zox_tst_tf_bodies[i]);
            zox_set(zox_tst_tf_entities[i], GroundFriction, { 1 });
        }
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_tf_clock);
    return zox_tst_physics_done(zox_tst_tf_clock.time, zox_tst_tf_seconds);
}

void zox_tst_terrain_friction_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_tf_clock, "terrain_friction");
    const float3 normal = zox_getv(zox_tst_tf_entities[0], Position3D);
    const float3 slippery = zox_getv(zox_tst_tf_entities[1], Position3D);
    const float normal_grip = zox_getv(zox_tst_tf_entities[0], GroundFriction);
    const float slippery_grip = zox_getv(zox_tst_tf_entities[1], GroundFriction);
    zox_log("[tst] [metric] terrain_friction: slid [%.3f] on normal blocks (grip %.2f), [%.3f] on slippery ones (grip %.2f)",
        normal.x - 1, normal_grip, slippery.x - 1, slippery_grip);
    zox_tst_check(zox_tst_float3_finite(normal) && zox_tst_float3_finite(slippery), "a body went NaN or infinite");
    zox_tst_check(normal_grip == 1, "on normal blocks its grip is [%.2f], not 1", normal_grip);
    zox_tst_check(fabsf(slippery_grip - zox_tst_tf_grip) < 0.001f, "on slippery blocks its grip is [%.2f], not their [%.2f]",
        slippery_grip, zox_tst_tf_grip);
    // sliding to a stop goes v0 / k: 4 / 6 on normal ground, 4 / 0.9 on slippery
    zox_tst_check(normal.x - 1 < 1, "it slid [%.3f] on normal blocks, under a metre expected", normal.x - 1);
    zox_tst_check(slippery.x - 1 > 3, "it slid [%.3f] on slippery blocks, past 3 metres expected", slippery.x - 1);
}
