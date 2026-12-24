// tst: walk_view, running and walking, over blocks too, and stopping hold the first person view: no tip, no sudden drop
//  - on the test level, a gamepad's stick ahead along a course (a block up, a drop, a block up again) with Auto Jump on
//    (a touchscreen's default), then let go: run, then
//    walked (each block stops it a moment, its run and lean gone at once)
//  - the camera keeps its turn (a running body leans, its head turns back by it: head_look.c) but for a little sway
//    as the body knocks a step (0.04 radians measured, the lean unheld was 0.25), and never snaps
//  - against the drawn body (its skeleton, eased up a step: collision_step_ease) its height only moves by the walk's
//    bob, a jump's crouch and a landing's dip (0.06m of it all measured)
//  - run: bash bsh/tst.sh walk_view
#define zox_tst_wv_walk 4.0     // seconds each
#define zox_tst_wv_stand 1.0
#define zox_tst_wv_parts 4
static int zox_tst_wv_stage = 0;
static double zox_tst_wv_time = 0;
static float4 zox_tst_wv_from;
static float zox_tst_wv_stood = 0;          // the camera's height over the body standing, metres
static float zox_tst_wv_turned = 0;         // the camera's most turn, radians
static float zox_tst_wv_snap = 0;           // and its most in one frame
static float4 zox_tst_wv_was;
static float zox_tst_wv_low = 0, zox_tst_wv_high = 0;   // its height's most off standing
static float zox_tst_wv_drop = 0;           // its fastest down against the body, metres a second
static float zox_tst_wv_last = 0;
static float zox_tst_wv_run = 0;            // the most RunBlend
static float3 zox_tst_wv_start;
static float zox_tst_wv_went = 0;

// blocks along its way, a block up at 3 to 5 and 8 on, three wide
static void zox_tst_wv_course(ecs* world, entity character) {
    const entity terrain = local_terrain;
    const float scale = zox_getv(terrain, BlockScale);
    const int3 feet = zox_tst_auto_jump_feet(world, character, scale);
    const int ground = terrain_voxel_at(world, terrain, int3_add(feet, int3_down));
    for (int d = 0; d <= 14; d++) for (int s = -1; s <= 1; s++) {
        terrain_queue_voxel(world, terrain, (int3) { feet.x + s, feet.y - 1, feet.z + d }, ground, 0);
        for (int y = 0; y <= 4; y++) {
            const byte solid = y == 0 && ((d >= 3 && d <= 5) || d >= 8);
            terrain_queue_voxel(world, terrain, (int3) { feet.x + s, feet.y + y, feet.z + d }, solid ? ground : 0, 0);
        }
    }
    float3 position = zox_getv(character, Position3D);
    position.x = (feet.x + 0.5f) * scale;
    position.z = (feet.z + 0.5f) * scale;
    zox_setv(character, Position3D, position);
    zox_setv(character, Rotation3D, quaternion_identity);
}

byte zox_tst_walk_view_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity camera = zox_tst_head_camera(world, skeleton);
    if (!zox_valid(camera)) {
        zox_tst_waiting = "the player's first person camera";
        return 0;
    }
    const double t = zox_current_time - zox_tst_wv_time;
    zox_tst_progress(zox_tst_wv_stage * 100 + t * 10);
    const float3 up = float4_rotate_float3(zox_getv(character, Rotation3D), float3_up);
    const float height = float3_dot(float3_sub(zox_getv(camera, Position3D), zox_getv(skeleton, Position3D)), up);
    if (zox_tst_wv_stage == 0) {
        zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
        spawn_device_button(world, prefab_zevice_button, zox_tst_pad, zox_btn_x, 6);
        zox_tst_wv_course(world, character);
        auto_jump = 1;
        zox_tst_wv_stage = 1;
        zox_tst_wv_time = zox_current_time;
        return 0;
    }
    if (zox_tst_wv_stage == 1) {
        zox_tst_waiting = "the gamepad's mode, standing";
        zox_tst_pad_stick = (float2) { 0, t < 0.1 ? 0.05f : 0 };
        if (t > 1.5) {
            zox_tst_wv_from = zox_tst_wv_was = zox_getv(camera, Rotation3D);
            zox_tst_wv_stood = zox_tst_wv_last = height;
            zox_tst_wv_start = zox_getv(character, Position3D);
            zox_tst_wv_stage = 2;
            zox_tst_wv_time = zox_current_time;
        }
        return 0;
    }
    zox_tst_waiting = "walking and stopping";
    const int part = zox_tst_wv_stage - 2;
    zox_tst_pad_stick = (float2) { 0, part % 2 ? 0 : 1 };
    zox_tst_pad_held[zox_btn_x] = part == 0;    // runs over the blocks, then walks
    const float d = fabsf(float4_dot(zox_tst_wv_from, zox_getv(camera, Rotation3D)));
    const float turned = 2 * acosf(d > 1 ? 1 : d);
    const float dt = (float) zox_delta_time;
    const float drop = dt > 0 ? (zox_tst_wv_last - height) / dt : 0;
    zox_tst_wv_turned = fmaxf(zox_tst_wv_turned, turned);
    const float d2 = fabsf(float4_dot(zox_tst_wv_was, zox_getv(camera, Rotation3D)));
    zox_tst_wv_snap = fmaxf(zox_tst_wv_snap, 2 * acosf(d2 > 1 ? 1 : d2));
    zox_tst_wv_was = zox_getv(camera, Rotation3D);
    zox_tst_wv_low = fminf(zox_tst_wv_low, height - zox_tst_wv_stood);
    zox_tst_wv_high = fmaxf(zox_tst_wv_high, height - zox_tst_wv_stood);
    zox_tst_wv_drop = fmaxf(zox_tst_wv_drop, drop);
    zox_tst_wv_run = fmaxf(zox_tst_wv_run, zox_getv(skeleton, RunBlend));
    zox_tst_wv_went = fmaxf(zox_tst_wv_went, float3_distance(zox_getv(character, Position3D), zox_tst_wv_start));
    zox_tst_wv_last = height;
    if (t < (part % 2 ? zox_tst_wv_stand : zox_tst_wv_walk)) {
        return 0;
    }
    zox_tst_wv_time = zox_current_time;
    if (++zox_tst_wv_stage < 2 + zox_tst_wv_parts) {
        return 0;
    }
    zox_tst_pad_stick = float2_zero;
    auto_jump = 0;
    return 1;
}

void zox_tst_walk_view_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] walk_view: went [%.2f]m, ran [%.2f], the camera turned [%.3f] and [%.3f] in a frame, its height [%.3f] to [%.3f]m off standing, fastest down [%.2f]m a second",
        zox_tst_wv_went, zox_tst_wv_run, zox_tst_wv_turned, zox_tst_wv_snap, zox_tst_wv_low, zox_tst_wv_high, zox_tst_wv_drop);
    zox_tst_check(zox_tst_wv_run > 0.5f, "it never ran [%.2f]", zox_tst_wv_run);
    zox_tst_check(zox_tst_wv_went > 1, "it only went [%.2f]m", zox_tst_wv_went);
    zox_tst_check(zox_tst_wv_low > -0.1f, "walking dropped the camera [%.3f]m", zox_tst_wv_low);
    zox_tst_check(zox_tst_wv_turned < 0.06f, "walking turned the camera [%.3f]", zox_tst_wv_turned);
    zox_tst_check(zox_tst_wv_snap < 0.04f, "walking snapped the camera [%.3f] in a frame", zox_tst_wv_snap);
}

void zox_tsts_walk_view(ecs* world) {
    (void) world;
    zox_tst_add("walk_view", zox_tst_walk_view_ready, zox_tst_walk_view_check, 60);
    zox_tst_set_game("walk_view");
    zox_tst_set_setup("walk_view", zox_tst_level_setup, 0);
}
