// manual test: balance_fall, a villager on real ground, by the engine's own frames: hit it stumbles and stays up; shoved hard it
//  falls, lies limp on the ground and gets up on its feet (bones/sys/balance.c)
//  - body_death.c's brick floor in an air chunk, its own systems and collision, at a fixed step (zox_tst_step)
//  - it has its movement while it stumbles, not while it's down, and again after; no bone's end goes under the floor past
//    0.2 blocks as it lies; up again it's upright, its feet back on the ground, where it fell
//  - run: bash bsh/tst.sh balance_fall
static byte zox_tst_balance_fall_stage = 0;
static entity zox_tst_balance_fall_npc = 0;
static int zox_tst_balance_fall_frame = 0;
static byte zox_tst_balance_fall_hit_most = 0, zox_tst_balance_fall_hit_locked = 0;     // the hit: its worst state, if it lost its movement
static byte zox_tst_balance_fall_fell = 0, zox_tst_balance_fall_lay = 0, zox_tst_balance_fall_locked = 0, zox_tst_balance_fall_after = 255, zox_tst_balance_fall_locks = 255;
static float zox_tst_balance_fall_low = 1, zox_tst_balance_fall_under = -1e9f, zox_tst_balance_fall_up = 0, zox_tst_balance_fall_seconds = 0, zox_tst_balance_fall_feet = 0;

static byte zox_tst_balance_fall_ready(ecs* world) {
    entity realm, terrain;
    zox_tst_step(1.0 / 60);
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (!zox_tst_balance_fall_stage) {
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 1; x <= 14; x++) for (byte z = 1; z <= 14; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = bricks, .position = (byte3) { x, 3, z } });
        }
        zox_tst_balance_fall_stage = 1;
        return 0;
    }
    if (!zox_tst_balance_fall_npc) {
        zox_tst_balance_fall_npc = spawn_character3_npc(world, zox_tst_realm_humanoid(world, realm), realm, terrain, 1, 0, 0,
            zox_tst_air_position(world, chunk, (float3) { 7, 5, 5 }), quaternion_identity, NULL);
        return 0;
    }
    const entity e = zox_tst_balance_fall_npc;
    const entity skeleton = get_skeleton(world, e);
    zox_tst_waiting = "the villager on the floor, its parts bodies";
    if (!zox_valid(skeleton) || !zox_has(skeleton, Balance) || !zox_has(skeleton, SimulationNear)) {
        return 0;
    }
    const byte state = zox_get(skeleton, Balance)->value.state;
    zox_tst_balance_fall_frame++;
    if (zox_tst_balance_fall_stage == 1) {
        if (zox_getv(e, Grounded) != ground_state_grounded || zox_has(e, DisableMovement)) {
            zox_tst_balance_fall_frame = 0;
            return 0;
        }
        zox_setv(e, Behaviour, zox_behaviour_idle);
        if (zox_tst_balance_fall_frame > 40) {
            physics3_kick(world, e, (float3) { 0, 0, 3.0f });
            zox_tst_balance_fall_stage = 2;
            zox_tst_balance_fall_frame = 0;
        }
        return 0;
    }
    zox_setv(e, Behaviour, zox_behaviour_idle);
    if (zox_tst_balance_fall_stage == 2) {
        zox_tst_waiting = "the hit's stumble";
        zox_tst_balance_fall_hit_most = state > zox_tst_balance_fall_hit_most ? state : zox_tst_balance_fall_hit_most;
        zox_tst_balance_fall_hit_locked |= zox_has(e, DisableMovement);
        if (zox_tst_balance_fall_frame > 100) {
            physics3_kick(world, e, (float3) { 0, 0, 13 });
            zox_tst_balance_fall_stage = 3;
            zox_tst_balance_fall_frame = 0;
        }
        return 0;
    }
    zox_tst_waiting = "it to fall and get up";
    const float up = float4_rotate_float3(zox_getv(e, Rotation3D), float3_up).y;
    const float scale = zox_getv(terrain, BlockScale);
    const float floor = (zox_getv(chunk, ChunkPosition).y * octree_size(zox_getv(terrain, NodeDepth)) + 4) * scale;
    zox_tst_balance_fall_low = fminf(zox_tst_balance_fall_low, up);
    if (state >= balance_falling) {
        zox_tst_balance_fall_fell = 1;
        zox_tst_balance_fall_locked |= zox_has(e, DisableMovement);
        zox_tst_balance_fall_seconds = zox_tst_balance_fall_frame / 60.0f;
    }
    if (state == balance_down) {
        zox_tst_balance_fall_lay |= zox_has(skeleton, Limp);
        if (zox_get(skeleton, Balance)->value.time > 0.5f) {
            zox_tst_balance_fall_under = fmaxf(zox_tst_balance_fall_under, zox_tst_body_death_lowest(world, skeleton, floor, scale));
        }
    }
    if (zox_tst_balance_fall_frame < 300) {
        return 0;
    }
    zox_tst_balance_fall_after = state;
    zox_tst_balance_fall_up = up;
    zox_tst_balance_fall_locks = zox_has(e, DisableMovement);
    zox_tst_balance_fall_feet = fabsf(zox_getv(e, Position3D).y - zox_getv(e, Bounds3D).y - floor) / scale;
    return 1;
}

static void zox_tst_balance_fall_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] balance_fall: hit, its worst state [%i]; shoved hard its up at least [%.2f], its lowest bone [%.2f] blocks under the floor, up again in [%.2f] seconds, its up [%.3f], [%.2f] blocks off the floor",
        zox_tst_balance_fall_hit_most, zox_tst_balance_fall_low, zox_tst_balance_fall_under, zox_tst_balance_fall_seconds, zox_tst_balance_fall_up, zox_tst_balance_fall_feet);
    zox_tst_check(zox_tst_balance_fall_hit_most == balance_unsteady, "a hit should make it stumble and no more, its worst state [%i]", zox_tst_balance_fall_hit_most);
    zox_tst_check(!zox_tst_balance_fall_hit_locked, "a hit took its movement");
    zox_tst_check(zox_tst_balance_fall_fell && zox_tst_balance_fall_low < 0.5f, "shoved hard it didn't fall, its up [%.2f]", zox_tst_balance_fall_low);
    zox_tst_check(zox_tst_balance_fall_locked, "it had its movement while it fell");
    zox_tst_check(zox_tst_balance_fall_lay, "it didn't lie limp");
    zox_tst_check(zox_tst_balance_fall_under < 0.2f, "a bone's end is [%.2f] blocks under the floor", zox_tst_balance_fall_under);
    zox_tst_check(zox_tst_balance_fall_after == balance_steady && zox_tst_balance_fall_up > 0.98f, "it isn't up again, state [%i], its up [%.3f]", zox_tst_balance_fall_after, zox_tst_balance_fall_up);
    zox_tst_check(!zox_tst_balance_fall_locks, "up again it hasn't its movement");
    zox_tst_check(zox_tst_balance_fall_feet < 0.1f, "up again it's [%.2f] blocks off the floor", zox_tst_balance_fall_feet);
}
