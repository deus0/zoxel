// manual test: handling_world, a villager in real land catches itself on it: shoved at a brick wall its hands go to the bricks
//  (bones/handling, terrains/voxel/collisions/sys/probe.c), then it carries a crate, by the engine's own frames
//  - balance_fall.c's brick floor in an air chunk, a wall across it, at a fixed step (zox_tst_step)
//  - a hand on the wall is where the wall's face is and never past it, stays put, and is its own again after; it stays up
//  - the crate lies on the bricks, is picked up off them, carried and put down again
//  - run: bash bsh/tst.sh handling_world (--record to watch)
#define zox_tst_handling_world_wall 9       // the wall's first row of blocks along z
#define zox_tst_handling_world_shove 6.0f
typedef struct {
    int braced;         // frames a hand held it up
    float off;          // metres a braced palm was off the wall's face
    float past;         // metres any palm was past it
    float left;         // of its arms' weight after
    byte worst, after;
    float rested;       // the crate, metres off the floor: lying, carried, put down
    float carried;
    float down;
    byte held;
} zox_tst_handling_world_measure;
static zox_tst_handling_world_measure zox_tst_handling_world;
static entity zox_tst_handling_world_npc = 0, zox_tst_handling_world_crate = 0;
static byte zox_tst_handling_world_stage = 0;
static int zox_tst_handling_world_frame = 0;

static float3 zox_tst_handling_world_palm(ecs* world, entity shoulder) {
    ik_arm arm;
    ik_arm_find(world, shoulder, &arm);
    const entity hand = arm.bones[arm.length - 1];
    const float3 palm = float3_scale(float3_add(float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition)),
        (float3) { 0, 0, zox_getv(hand, BoneSize).z }), zox_has(hand, Scale1) ? zox_getv(hand, Scale1) : 1);
    return float3_add(zox_getv(hand, Position3D), float4_rotate_float3(zox_getv(hand, Rotation3D), palm));
}

static void zox_tst_handling_world_hands(ecs* world, entity skeleton, float face) {
    zox_tst_handling_world_measure* m = &zox_tst_handling_world;
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    m->left = 0;
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone) || !zox_has(bone, LimbHold) || !zox_has(bone, ShoulderBone)) {
            continue;
        }
        const limb_hold* l = &zox_get(bone, LimbHold)->value;
        const float3 palm = zox_tst_handling_world_palm(world, bone);
        m->past = fmaxf(m->past, palm.z - face);
        m->left = fmaxf(m->left, l->blend);
        if (l->state == limb_bracing && l->braced > 0) {
            m->braced++;
            m->off = fmaxf(m->off, fabsf(palm.z - face));
        }
    }
}

static byte zox_tst_handling_world_ready(ecs* world) {
    entity realm, terrain;
    zox_tst_step(1.0 / 60);
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    zox_tst_handling_world_measure* m = &zox_tst_handling_world;
    if (!zox_tst_handling_world_stage) {
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 1; x <= 14; x++) for (byte z = 1; z <= 14; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = bricks, .position = (byte3) { x, 3, z } });
        }
        for (byte x = 1; x <= 14; x++) for (byte y = 4; y <= 8; y++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = bricks, .position = (byte3) { x, y, zox_tst_handling_world_wall } });
        }
        zox_tst_handling_world_stage = 1;
        return 0;
    }
    const float scale = zox_getv(terrain, BlockScale);
    const float3 corner = zox_tst_air_position(world, chunk, (float3) { 7, 3.5f, zox_tst_handling_world_wall - 0.5f });
    const float floor = corner.y, face = corner.z;
    if (!zox_tst_handling_world_npc) {
        zox_tst_handling_world_npc = spawn_character3_npc(world, zox_tst_realm_humanoid(world, realm), realm, terrain, 1, 0, 0,
            (float3) { corner.x, floor + 1.5f * scale, face - 1.3f * scale }, quaternion_identity, NULL);
        return 0;
    }
    const entity e = zox_tst_handling_world_npc;
    const entity skeleton = get_skeleton(world, e);
    zox_tst_waiting = "the villager on the floor, its parts bodies";
    if (!zox_valid(skeleton) || !zox_has(skeleton, Balance) || !zox_has(skeleton, SimulationNear) || !zox_has(skeleton, Handling)) {
        return 0;
    }
    const byte state = zox_get(skeleton, Balance)->value.state;
    const int f = ++zox_tst_handling_world_frame;
    zox_tst_progress(zox_tst_handling_world_stage * 1000 + f);
    if (zox_tst_handling_world_stage == 1) {
        if (zox_getv(e, Grounded) != ground_state_grounded || zox_has(e, DisableMovement)) {
            zox_tst_handling_world_frame = 0;
            return 0;
        }
        zox_setv(e, Behaviour, zox_behaviour_idle);
        if (f == 1) {
            // where it wandered off to before it was told not to, undone: it faces the wall
            zox_setv(e, Position3D, ((float3) { corner.x, zox_getv(e, Position3D).y, face - 1.3f * scale }));
            zox_setv(e, Rotation3D, quaternion_identity);
            zox_setv(e, FaceDirection, float3_zero);
            zox_setv(e, Velocity3D, float3_zero);
        }
        if (f > 40) {
            physics3_kick(world, e, (float3) { 0, 0, zox_tst_handling_world_shove });
            zox_tst_handling_world_stage = 2;
            zox_tst_handling_world_frame = 0;
        }
        return 0;
    }
    zox_setv(e, Behaviour, zox_behaviour_idle);
    if (zox_tst_handling_world_stage == 2) {
        zox_tst_waiting = "it to catch itself on the wall";
        m->worst = state > m->worst ? state : m->worst;
        zox_tst_handling_world_hands(world, skeleton, face);
        if (f > 200) {
            m->after = state;
            // turned from the wall, a crate ahead of it
            zox_setv(e, Rotation3D, quaternion_from_axis_angle(float3_up, (float) M_PI));
            zox_tst_handling_world_crate = zox_tst_loose_box(world, float3_add(zox_getv(e, Position3D),
                (float3) { 0, 0, -0.8f * scale }), float3_single(0.22f * scale), 4);
            zox_set_link(world, zox_tst_handling_world_crate, TerrainLink, terrain);
            zox_tst_handling_world_stage = 3;
            zox_tst_handling_world_frame = 0;
        }
        return 0;
    }
    zox_tst_waiting = "the crate to be carried";
    const entity crate = zox_tst_handling_world_crate;
    const float over = zox_getv(crate, Position3D).y - zox_getv(crate, Bounds3D).y - floor;
    if (f == 90) {
        m->rested = over;
        body_hold(world, e, crate);
    } else if (f == 210) {
        m->held = body_holds(world, e, crate);
        m->carried = over;
        body_let_go(world, e);
    }
    m->down = over;
    return f > 330;
}

static void zox_tst_handling_world_check(ecs* world) {
    (void) world;
    const zox_tst_handling_world_measure* m = &zox_tst_handling_world;
    zox_log("[tst] [metric] handling_world: braced [%i] hand frames, a palm [%.4f] off the bricks and [%.4f] past, its worst state [%i] then [%i], arms [%.2f]; a crate lies [%.3f] over them, held [%i] at [%.3f], put down [%.3f]",
        m->braced, m->off, m->past, m->worst, m->after, m->left, m->rested, m->held, m->carried, m->down);
    zox_tst_check(m->braced, "it never put a hand on the bricks");
    zox_tst_check(m->off < 0.01f, "a palm on the bricks was [%.4f] off them", m->off);
    zox_tst_check(m->past < 0.01f, "a palm went [%.4f] into the bricks", m->past);
    zox_tst_check(m->worst < balance_falling && m->after == balance_steady && m->left < 0.01f, "its worst state [%i], after [%i], its arms [%.2f] held out", m->worst, m->after, m->left);
    zox_tst_check(fabsf(m->rested) < 0.03f && fabsf(m->down) < 0.03f, "the crate lay [%.3f] over the bricks, put down [%.3f]", m->rested, m->down);
    zox_tst_check(m->held && m->carried > 0.1f, "held [%i], the crate is [%.3f] off the bricks", m->held, m->carried);
}
