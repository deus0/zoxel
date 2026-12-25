// tst: body_stairs, a body walks up stairs rising smoothly (doc/design/physics.md: stairs are climbed by the feet)
//  - a villager (zox_tst_npc_world) on a brick floor in an air chunk (its top y 4), stairs (BlockStairs) up along +x:
//    x 6 to 9, each a block over the last (y 4 to 7), a landing after (x 10 to 13, y 7)
//  - walked along +x (its own move off: DisableMovement): its collider steps a whole block up onto each
//    (physics3_unblock), its skeleton (drawn, an XR view on its head) eases up after it (collision_step_ease): never
//    faster than 15 blocks a second (a step's block in a frame: 20 at 20fps, 60 at 60), and up on the landing
//  - at 30fps by its own clock: there a leg reaching the next step pushed its body back off it for ever (collision_parts)
//  - its feet planted (PlantFeet, as XR's): a foot left on the step under its feet as it rises (FootLift a block
//    down, collision_feet), its target there (bones/ik/sys/feet.c)
//  - run: bash bsh/tst.sh body_stairs
byte zox_tst_body_stairs_stage = 0;
entity zox_tst_body_stairs_npc = 0;
double zox_tst_body_stairs_time = 0;
float zox_tst_body_stairs_from = 0;     // its feet's block height at the start
float zox_tst_body_stairs_climbed = 0;  // blocks its body rose
float zox_tst_body_stairs_jump = 0;     // the fastest its skeleton rose (blocks a second, over a frame)
float zox_tst_body_stairs_drawn = -1;   // its skeleton's height last frame (blocks)
float zox_tst_body_stairs_x = 0;
float zox_tst_body_stairs_lift = 0;     // the lowest a foot was lifted (blocks)
float zox_tst_body_stairs_under = 0;    // that foot's target under the body's feet (blocks)

// 1 brick, 2 stairs, 0 air
static inline byte zox_tst_body_stairs_at(int x, int y, int z) {
    if (z < 1 || z > 14 || x < 1 || x > 14) {
        return 0;
    }
    if (y == 3) {
        return 1;
    }
    if (x >= 6 && x <= 9 && y == 4 + x - 6 && z >= 5 && z <= 9) {
        return 2;
    }
    return x >= 10 && x <= 13 && y >= 4 && y <= 7 && z >= 5 && z <= 9;
}

byte zox_tst_body_stairs_ready(ecs* world) {
    zox_tst_step(1.0 / 30);
    entity realm, terrain;
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (zox_tst_body_stairs_stage == 0) {
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        const byte stairs = zox_getv(zox_tst_air_block(world, zox_id(BlockStairs)), BlockIndex);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 1; x <= 14; x++) for (byte y = 3; y <= 7; y++) for (byte z = 1; z <= 14; z++) {
            const byte at = zox_tst_body_stairs_at(x, y, z);
            if (at) {
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = at == 2 ? stairs : bricks, .position = (byte3) { x, y, z } });
            }
        }
        zox_tst_body_stairs_stage = 1;
        return 0;
    }
    if (!zox_tst_body_stairs_npc) {
        zox_tst_body_stairs_npc = spawn_character3_npc(world, zox_tst_realm_humanoid(world, realm), realm, terrain, 1, 0, 0,
            zox_tst_air_position(world, chunk, (float3) { 3, 5, 7 }), quaternion_identity, NULL);
        zox_add(zox_tst_body_stairs_npc, DisableMovement);  // its walk the test's, not its own mind's
        return 0;
    }
    const entity e = zox_tst_body_stairs_npc;
    const entity skeleton = get_skeleton(world, e);
    const float scale = zox_getv(terrain, BlockScale);
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const int3 c = zox_getv(chunk, ChunkPosition);
    const float3 p = zox_getv(e, Position3D);
    zox_tst_body_stairs_x = p.x / scale - c.x * length;
    const float y = p.y / scale - c.y * length;
    if (zox_tst_body_stairs_stage == 1) {
        zox_tst_waiting = "the villager on the floor, its parts bodies";
        if (!zox_valid(skeleton) || !zox_has(e, SimulationNear) || zox_getv(e, Grounded) != ground_state_grounded) {
            return 0;
        }
        zox_setv(e, Rotation3D, quaternion_from_euler((float3) { 0, -90 * degreesToRadians, 0 }));
        zox_add(skeleton, PlantFeet);
        zox_tst_body_stairs_from = y;
        zox_tst_body_stairs_stage = 2;
        zox_tst_body_stairs_time = zox_current_time;
        return 0;
    }
    zox_tst_waiting = "the villager up the stairs";
    float3 velocity = zox_getv(e, Velocity3D);
    velocity.x = 1.5f;
    velocity.z = 0;
    zox_setv(e, Velocity3D, velocity);
    zox_tst_body_stairs_climbed = float_max(zox_tst_body_stairs_climbed, y - zox_tst_body_stairs_from);
    const float drawn = zox_getv(skeleton, Position3D).y / scale - c.y * length;
    if (zox_tst_body_stairs_drawn >= 0) {
        zox_tst_body_stairs_jump = float_max(zox_tst_body_stairs_jump, (drawn - zox_tst_body_stairs_drawn) / (float) zox_delta_time);
    }
    zox_tst_body_stairs_drawn = drawn;
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; i < bones->length; i++) {
        const entity thigh = bones->value[i];
        if (zox_has(thigh, FootLift) && zox_getv(thigh, FootLift) / scale < zox_tst_body_stairs_lift) {
            zox_tst_body_stairs_lift = zox_getv(thigh, FootLift) / scale;
            zox_tst_body_stairs_under = (p.y - zox_getv(e, Bounds3D).y - zox_getv(thigh, IKTarget).y) / scale;
        }
    }
    return zox_tst_body_stairs_x > 11.5f || zox_current_time - zox_tst_body_stairs_time > 8;
}

void zox_tst_body_stairs_check(ecs* world) {
    zox_log("[tst] body_stairs: at x [%.2f], climbed [%.2f] blocks, its skeleton rose at most [%.2f] blocks a second",
        zox_tst_body_stairs_x, zox_tst_body_stairs_climbed, zox_tst_body_stairs_jump);
    zox_tst_check(zox_tst_body_stairs_climbed > 3.9f, "it didn't climb the stairs, [%f] blocks", zox_tst_body_stairs_climbed);
    zox_log("[tst] body_stairs: a foot lifted [%.2f] blocks, its target [%.2f] under the body's feet",
        zox_tst_body_stairs_lift, zox_tst_body_stairs_under);
    zox_tst_check(zox_tst_body_stairs_lift < -0.9f, "no foot left on the step under it: lifted [%f]", zox_tst_body_stairs_lift);
    zox_tst_check(zox_tst_body_stairs_under > 0.5f, "its foot's target [%f] blocks under its feet", zox_tst_body_stairs_under);
    zox_tst_check(zox_tst_body_stairs_jump < 15, "its skeleton jumped up [%f] blocks a second", zox_tst_body_stairs_jump);
}

