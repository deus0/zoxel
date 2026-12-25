// tst: player_camera, a player's camera put in third person and back (set_player_camera_mode), twice over
//  - a body in the void turned off the world's axes; third person starts behind it, looking its way
//  - S held past orbit_auto_delay: the body backs towards the camera, neither turning (the camera swung behind the
//    walk, S turned with it, round and round)
//  - back in first person the camera's on the head bone at its eyes, looking the body's way (it was left at the
//    preset's place, on the body its look didn't pitch)
//  - run: bash bsh/tst.sh player_camera
#define zox_tst_pc_back 2.5     // seconds S is held
static int zox_tst_pc_round = 0;
static byte zox_tst_pc_stage = 0;
static double zox_tst_pc_time = 0;
static float zox_tst_pc_camera_yaw, zox_tst_pc_body_yaw;
static float3 zox_tst_pc_from;

// the way it faces round +y, radians: a camera looks along -z, a character faces +z
static float zox_tst_pc_yaw(ecs* world, entity e, float z) {
    const float3 forward = float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, z });
    return atan2f(forward.x, forward.z);
}

static float zox_tst_pc_between(float a, float b) {
    return fabsf(atan2f(sinf(a - b), cosf(a - b)));
}

static byte zox_tst_pc_next(byte stage) {
    zox_tst_pc_stage = stage;
    zox_tst_pc_time = zox_current_time;
    return 0;
}

static byte zox_tst_player_camera_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    const double t = zox_current_time - zox_tst_pc_time;
    const float camera_yaw = zox_tst_pc_yaw(world, camera, -1), body_yaw = zox_tst_pc_yaw(world, character, 1);
    zox_tst_progress(zox_tst_pc_round * 1000 + zox_tst_pc_stage * 100 + t * 10);
    if (zox_tst_pc_stage == 0) {
        movement_unlock(world, character, movement_lock_chunk);     // the void has no chunk to wait for
        zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, 2 + zox_tst_pc_round));
        zox_setv(character, FaceDirection, float3_zero);     // the walk before left one, it would turn it back
        zox_setv(character, Omega3D, float3_zero);
        return zox_tst_pc_next(4);
    }
    if (zox_tst_pc_stage == 4) {
        zox_tst_waiting = "the body turned, at rest";
        if (t < 0.5) {
            return 0;
        }
        set_player_camera_mode(world, dbg_player, zox_camera_state_third_person);
        return zox_tst_pc_next(1);
    }
    if (zox_tst_pc_stage == 1) {
        zox_tst_waiting = "third person";
        if (t < 0.2) {
            return 0;
        }
        const float off = zox_tst_pc_between(camera_yaw, body_yaw);
        zox_tst_check(zox_get_link(world, camera, CameraTarget) == character, "it orbits [%s], not the character",
            zox_getn(zox_get_link(world, camera, CameraTarget)));
        zox_tst_check(off < 0.1f, "third person looks [%.2f] radians off the body's way", off);
        zox_tst_pc_camera_yaw = camera_yaw;
        zox_tst_pc_body_yaw = body_yaw;
        zox_tst_pc_from = zox_getv(character, Position3D);
        return zox_tst_pc_next(2);
    }
    if (zox_tst_pc_stage == 2) {
        zox_tst_waiting = "S held";
        player_script_stick = (float2) { 0, t < zox_tst_pc_back ? -1 : 0 };
        if (t < zox_tst_pc_back) {
            return 0;
        }
        const float3 went = float3_sub(zox_getv(character, Position3D), zox_tst_pc_from);
        const float back = -went.x * sinf(zox_tst_pc_camera_yaw) - went.z * cosf(zox_tst_pc_camera_yaw);
        const float turned = zox_tst_pc_between(camera_yaw, zox_tst_pc_camera_yaw);
        const float body_turned = zox_tst_pc_between(body_yaw, zox_tst_pc_body_yaw);
        zox_log("[tst] [metric] player_camera: S went [%.2f]m, [%.2f]m back, the camera turned [%.3f], the body [%.3f]",
            float3_length(went), back, turned, body_turned);
        zox_tst_check(back > 1 && back > float3_length(went) * 0.95f, "S went [%.2f]m, [%.2f]m of it back",
            float3_length(went), back);
        zox_tst_check(turned < 0.1f && body_turned < 0.1f, "S turned the camera [%.2f], the body [%.2f] radians",
            turned, body_turned);
        set_player_camera_mode(world, dbg_player, zox_camera_state_first_person);
        return zox_tst_pc_next(3);
    }
    zox_tst_waiting = "first person";
    if (t < 0.2) {
        return 0;
    }
    const entity skeleton = get_skeleton(world, character);
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    const float eyes = float3_distance(zox_getv(camera, LocalPosition3D), head_camera_offset(world, skeleton, head));
    const float off = zox_tst_pc_between(camera_yaw, body_yaw);
    zox_tst_check(zox_get_parent(world, camera) == head, "first person is on [%s], not the head",
        zox_getn(zox_get_parent(world, camera)));
    zox_tst_check(eyes < 0.05f, "first person is [%.2f]m from the eyes", eyes);
    zox_tst_check(off < 0.1f, "first person looks [%.2f] radians off the body's way", off);
    zox_tst_pc_next(0);
    return ++zox_tst_pc_round == 2;
}

static void zox_tst_player_camera_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pc_round == 2, "it stopped at round [%i] stage [%i]", zox_tst_pc_round, zox_tst_pc_stage);
}
