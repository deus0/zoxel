// tst: body_death, a dead body falls as a ragdoll (doc/design/physics.md Bodies: its fall is its death) and lies
//  - a villager (zox_tst_npc_world) on a brick floor in an air chunk (its top y 4), killed as death_system does
//  - the skeleton limp, the body down, and its speed under 0.05 m/s for three samples
//  - no bone's end under the floor past 0.15 blocks (bones/sys/bodies.c bone_limp_step)
//  - run: bash bsh/tst.sh body_death
byte zox_tst_body_death_stage = 0;
entity zox_tst_body_death_npc = 0;
float zox_tst_body_death_up = 1;        // its up along the sky's
float zox_tst_body_death_speed = 0;     // metres a second
float zox_tst_body_death_under = 0;     // its lowest bone end under the floor (blocks)
byte zox_tst_body_death_limp = 0;
int zox_tst_body_death_settled = 0;   // samples in a row it has fallen limp and still

// its lowest bone's end (each bone's middle twice off its joint) under the floor's top, blocks
static float zox_tst_body_death_lowest(ecs* world, entity skeleton, float floor, float scale) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    float under = -1e9f;
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone) || zox_has(bone, WornBone)) {
            continue;
        }
        const float3 middle = float3_scale(float3_sub(zox_getv(bone, BoneCentre), zox_getv(bone, BonePosition)), zox_getv(bone, Scale1));
        const float3 end = float3_add(zox_getv(bone, Position3D), float4_rotate_float3(zox_getv(bone, Rotation3D), float3_scale(middle, 2)));
        under = float_max(under, (floor - end.y) / scale);
    }
    return under;
}

byte zox_tst_body_death_ready(ecs* world) {
    entity realm, terrain;
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (zox_tst_body_death_stage == 0) {
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 1; x <= 14; x++) for (byte z = 1; z <= 14; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = bricks, .position = (byte3) { x, 3, z } });
        }
        zox_tst_body_death_stage = 1;
        return 0;
    }
    if (!zox_tst_body_death_npc) {
        zox_tst_body_death_npc = spawn_character3_npc(world, zox_tst_realm_humanoid(world, realm), realm, terrain, 1, 0, 0,
            zox_tst_air_position(world, chunk, (float3) { 7, 5, 7 }), quaternion_identity, NULL);
        zox_add(zox_tst_body_death_npc, DisableMovement);
        return 0;
    }
    const entity e = zox_tst_body_death_npc;
    const entity skeleton = get_skeleton(world, e);
    if (zox_tst_body_death_stage == 1) {
        zox_tst_waiting = "the villager on the floor, its parts bodies";
        if (!zox_valid(skeleton) || !zox_has(e, SimulationNear) || zox_getv(e, Grounded) != ground_state_grounded) {
            return 0;
        }
        movement_lock(world, e, movement_lock_dead);    // as death_system kills it
        zox_add(e, Dead);
        zox_setv(e, DiedTime, zox_current_time);
        zox_tst_body_death_stage = 2;
        return 0;
    }
    if (!zox_valid(skeleton) || !zox_has(skeleton, BoneLinks)) {
        zox_tst_waiting = "the dead body's skeleton";
        zox_tst_body_death_settled = 0;
        return 0;
    }
    zox_tst_body_death_up = float4_rotate_float3(zox_getv(e, Rotation3D), float3_up).y;
    zox_tst_body_death_speed = float3_length(zox_getv(e, Velocity3D));
    zox_tst_body_death_limp = zox_has(skeleton, Limp);
    static char waiting[128];
    const byte fallen = zox_tst_body_death_limp && zox_tst_body_death_up < 0.5f && zox_tst_body_death_speed < 0.05f;
    snprintf(waiting, sizeof(waiting), "the body to fall and lie, now at [%.3f] m/s, up [%.2f]",
        zox_tst_body_death_speed, zox_tst_body_death_up);
    zox_tst_waiting = waiting;
    zox_tst_body_death_settled = fallen ? zox_tst_body_death_settled + 1 : 0;
    if (zox_tst_body_death_settled < 3) {
        return 0;
    }
    const float scale = zox_getv(terrain, BlockScale);
    const float floor = (zox_getv(chunk, ChunkPosition).y * octree_size(zox_getv(terrain, NodeDepth)) + 4) * scale;
    zox_tst_body_death_under = zox_tst_body_death_lowest(world, skeleton, floor, scale);
    return 1;
}

void zox_tst_body_death_check(ecs* world) {
    zox_log("[tst] body_death: limp [%i], its up [%.2f], speed [%.3f], its lowest bone [%.3f] blocks under the floor",
        zox_tst_body_death_limp, zox_tst_body_death_up, zox_tst_body_death_speed, zox_tst_body_death_under);
    zox_tst_check(zox_tst_body_death_limp, "its skeleton isn't limp");
    zox_tst_check(zox_tst_body_death_up < 0.5f, "it didn't fall: its up [%f]", zox_tst_body_death_up);
    zox_tst_check(zox_tst_body_death_speed < 0.05f, "it isn't lying still: [%f] m/s", zox_tst_body_death_speed);
    zox_tst_check(zox_tst_body_death_under < 0.15f, "a bone's end is [%f] blocks under the floor", zox_tst_body_death_under);
}
