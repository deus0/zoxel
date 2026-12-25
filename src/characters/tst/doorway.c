// tst: doorway, a character walks through a doorway 1 block wide and 2 tall (a body fits: tst body_views)
//  - a character (character.c) on a brick floor in an air chunk (air_chunk.c, no game, no player): a brick wall across x 8
//    (z 2..13, y 4..7) with a doorway at z 7, y 4 and 5 (the 2 blocks over the floor)
//  - walked at it along +x (its velocity, as footsteps does) for a few seconds, facing it, at the doorway's middle
//    (zox_tst_doorway_off=0.1: a tenth of a block off it)
//  - it's through: past the wall (x over 9), on the floor still
//  - doorway_turned: the same, its body facing 35 degrees off its walk (a headset's body faces the head, not the
//    stick's way), turned there by its facing's capped torque (FaceDirection, character3_turn): turned, its square
//    footprint (0.81 by 0.81) is 1.13 across, wider than the doorway; the frame's contacts turn it to fit (a body
//    squeezes through, doc/design/physics.md), its facing turns it back past it (set its Rotation3D each frame, it
//    wedged, or got through by luck)
//  - doorway_wedged: turned 45 degrees, its corner between the doorway's edges, its front faces on them at right angles
//    (a slow approach turns it there: short frames, one edge met first and its contact's spin), turned to fit the same
//  - tight_gap: turned 35 degrees, it stands in the doorway: on its floor every frame (the two sides took all its contacts,
//    it sank and couldn't jump), turned to fit a little a frame, not all at once
//  - the 5 second timeout counts only while stuck: the farthest x so far (zox_tst_doorway_best) resets it, time by distance
//  - run: bash bsh/tst.sh doorway (and with your settings, Block Res 5: zox_tst_settings=~/.config/zoxel/settings.cfg)
byte zox_tst_doorway_stage = 0;
double zox_tst_doorway_time = 0;
float zox_tst_doorway_x = 0, zox_tst_doorway_start_x = 0, zox_tst_doorway_best = 0;
float zox_tst_doorway_yaw = 0;  // degrees the body's turned off its walk (doorway_turned)
float zox_tst_doorway_speed = 2;
float zox_tst_doorway_off = 7;  // the doorway's middle (block 7), zox_tst_doorway_off=<blocks> walks up off it

static inline byte zox_tst_doorway_at(int x, int y, int z) {
    if (y == 3) {
        return x >= 1 && x <= 14 && z >= 1 && z <= 14;
    }
    return x == 8 && y >= 4 && y <= 7 && z >= 2 && z <= 13 && !(z == 7 && y <= 5);
}

byte zox_tst_doorway_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    const entity terrain = zox_tst_world_terrain;
    if (zox_tst_doorway_stage == 0) {
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 1; x <= 14; x++) for (byte y = 3; y <= 7; y++) for (byte z = 1; z <= 14; z++) {
            if (zox_tst_doorway_at(x, y, z)) {
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = bricks, .position = (byte3) { x, y, z } });
            }
        }
        zox_tst_doorway_stage = 1;
        zox_tst_doorway_time = zox_current_time;
        return 0;
    }
    if (zox_tst_doorway_stage == 1) {
        // every brick in the chunk, its update done
        zox_tst_waiting = "the wall to be built";
        if (zox_has(chunk, ChunkUpdate)) {
            return 0;
        }
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        for (byte x = 1; x <= 14; x++) for (byte y = 3; y <= 7; y++) for (byte z = 1; z <= 14; z++) {
            if (zox_tst_doorway_at(x, y, z) && zox_tst_chunk_voxel(world, chunk, (byte3) { x, y, z }) != bricks) {
                return 0;
            }
        }
        zox_tst_doorway_stage = 2;
        return 0;
    }
    const entity e = zox_tst_body_ready(world, terrain, zox_tst_air_position(world, chunk, (float3) { 4, 5, 7 }));
    if (!e) {
        return 0;
    }
    const float scale = zox_getv(terrain, BlockScale);
    const int3 c = zox_getv(chunk, ChunkPosition);
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    zox_tst_doorway_x = zox_getv(e, Position3D).x / scale - c.x * length;
    if (zox_tst_doorway_stage == 2) {
        zox_tst_waiting = "the character to land on the floor";
        if (zox_getv(e, Grounded) != ground_state_grounded) {
            return 0;
        }
        // facing +x, at the doorway's middle (or off it)
        if (getenv("zox_tst_doorway_off")) {
            zox_tst_doorway_off = 7 + atof(getenv("zox_tst_doorway_off"));
        }
        float3 position = zox_getv(e, Position3D);
        position.z = zox_tst_air_position(world, chunk, (float3) { 0, 0, zox_tst_doorway_off }).z;   // off the middle, as a player walks up
        zox_setv(e, Position3D, position);
        zox_tst_doorway_start_x = zox_tst_doorway_x;
        zox_tst_doorway_best = zox_tst_doorway_start_x;
        zox_setv(e, Rotation3D, quaternion_from_euler((float3) { 0, (zox_tst_doorway_yaw - 90) * degreesToRadians, 0 }));
        zox_tst_doorway_stage = 3;
        zox_tst_doorway_time = zox_current_time;
        return 0;
    }
    zox_tst_waiting = "the character to walk through the doorway";
    float3 velocity = zox_getv(e, Velocity3D);
    velocity.x = zox_tst_doorway_speed;
    velocity.z = 0;
    zox_setv(e, Velocity3D, velocity);
    // facing its yaw by its turn's capped torque (the move's, character3_turn), as a headset's body faces its head: the
    //  frame's contacts turn it past what fits (it squeezes through), its facing turns it back after
    const float4 facing = quaternion_from_euler((float3) { 0, (zox_tst_doorway_yaw - 90) * degreesToRadians, 0 });
    zox_setv(e, FaceDirection, float4_rotate_float3(facing, (float3) { 0, 0, is_camera_positive_z ? 1 : -1 }));
    // the 5 seconds count only while stuck: a new far x resets the time
    if (zox_tst_doorway_x > zox_tst_doorway_best + 0.05) {
        zox_tst_doorway_best = zox_tst_doorway_x;
        zox_tst_doorway_time = zox_current_time;
    }
    return zox_tst_doorway_x > 11 || zox_current_time - zox_tst_doorway_time > 5;
}

void zox_tst_doorway_check(ecs* world) {
    const entity e = zox_tst_body;
    const float3 bounds = zox_valid(e) ? zox_getv(e, Bounds3D) : float3_zero;
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    zox_log("[tst] [metric] doorway walked from x [%.1f] to [%.1f], the body [%.3f] tall [%.3f] by [%.3f] (blocks)",
        zox_tst_doorway_start_x, zox_tst_doorway_x, bounds.y * 2 / scale, bounds.x * 2 / scale, bounds.z * 2 / scale);
    zox_tst_check(zox_tst_doorway_stage == 3, "the test stopped at stage [%i]", zox_tst_doorway_stage);
    zox_tst_check(zox_tst_doorway_x > 9.5f, "stuck at x [%.1f], the wall is at 8 to 9", zox_tst_doorway_x);
}

byte zox_tst_doorway_turned_ready(ecs* world) {
    zox_tst_doorway_yaw = 35;
    zox_tst_doorway_speed = 1;
    return zox_tst_doorway_ready(world);
}

// its corner first: its two front faces on the doorway's edges at once, at right angles (doorway_wedged)
byte zox_tst_doorway_wedged_ready(ecs* world) {
    zox_tst_doorway_yaw = 45;
    zox_tst_doorway_speed = 1;
    return zox_tst_doorway_ready(world);
}

#define zox_tst_gap_seconds 2.0
#define zox_tst_gap_turn 4.0f       // degrees, the most in a frame
static int zox_tst_gap_frames = 0, zox_tst_gap_air = 0;
static float zox_tst_gap_turned = 0, zox_tst_gap_low = 0, zox_tst_gap_y = 0;
static float4 zox_tst_gap_was;
static double zox_tst_gap_time = 0;

byte zox_tst_tight_gap_ready(ecs* world) {
    zox_delta_time_override = 1.0 / 60.0;
    zox_delta_time_override_count = 2;
    if (zox_tst_doorway_stage < 3) {
        zox_tst_doorway_yaw = 35;
        zox_tst_doorway_ready(world);
        if (zox_tst_doorway_stage == 3) {
            float3 position = zox_getv(zox_tst_body, Position3D);
            position.x = zox_tst_air_position(world, zox_tst_air_chunk(world), (float3) { 8, 0, 7 }).x;
            zox_setv(zox_tst_body, Position3D, position);
            zox_tst_gap_y = position.y;
            zox_tst_gap_time = zox_current_time;
        }
        return 0;
    }
    zox_tst_waiting = "the character standing in the doorway";
    const entity e = zox_tst_body;
    const float4 now = zox_getv(e, Rotation3D);
    // it's asked to face 35 degrees off the doorway all along
    zox_setv(e, FaceDirection, float4_rotate_float3(quaternion_from_euler((float3) { 0, (zox_tst_doorway_yaw - 90) * degreesToRadians, 0 }),
        (float3) { 0, 0, is_camera_positive_z ? 1 : -1 }));
    if (zox_tst_gap_frames++ > 1) {     // set there a frame ago
        zox_tst_gap_air += zox_getv(e, Grounded) != ground_state_grounded;
        zox_tst_gap_low = fmaxf(zox_tst_gap_low, zox_tst_gap_y - zox_getv(e, Position3D).y);
        zox_tst_gap_turned = fmaxf(zox_tst_gap_turned, 2 * acosf(fminf(1, fabsf(float4_dot(zox_tst_gap_was, now)))) / degreesToRadians);
    }
    zox_tst_gap_was = now;
    zox_tst_progress(zox_tst_gap_frames);
    return zox_current_time - zox_tst_gap_time > zox_tst_gap_seconds;
}

void zox_tst_tight_gap_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] tight_gap: [%i] frames, off its floor [%i], sank [%.4f], turned [%.2f] degrees in a frame", zox_tst_gap_frames,
        zox_tst_gap_air, zox_tst_gap_low, zox_tst_gap_turned);
    zox_tst_check(zox_tst_gap_frames > 60, "only [%i] frames", zox_tst_gap_frames);
    zox_tst_check(!zox_tst_gap_air, "off its floor [%i] frames of [%i]", zox_tst_gap_air, zox_tst_gap_frames);
    zox_tst_check(zox_tst_gap_low < 0.005f, "it sank [%.4f] into its floor", zox_tst_gap_low);
    zox_tst_check(zox_tst_gap_turned < zox_tst_gap_turn, "it turned [%.2f] degrees in a frame", zox_tst_gap_turned);
}

void zox_tsts_doorway(ecs* world) {
    zox_tst_add("tight_gap", zox_tst_tight_gap_ready, zox_tst_tight_gap_check, 120);
    zox_tst_set_setup("tight_gap", NULL, 1);
    zox_tst_add("doorway", zox_tst_doorway_ready, zox_tst_doorway_check, 120);
    zox_tst_set_setup("doorway", NULL, 1);
    zox_tst_add("doorway_turned", zox_tst_doorway_turned_ready, zox_tst_doorway_check, 120);
    zox_tst_set_setup("doorway_turned", NULL, 1);
    zox_tst_add("doorway_wedged", zox_tst_doorway_wedged_ready, zox_tst_doorway_check, 120);
    zox_tst_set_setup("doorway_wedged", NULL, 1);
}
