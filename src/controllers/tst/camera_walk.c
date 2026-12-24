// tst: camera_walk, a player walking about at random, the camera recorded every frame and gone over
//  - on the test level, bumps a block high put about it, a gamepad's sticks and buttons held at random a moment at a
//    time: walking and running every way, looking round, jumping, crouching, punching, standing; in first person,
//    then third. Its picks are its seed's (zox_tst_seed), a frame 1/60s, so a walk plays again
//  - every frame to tst/controllers/camera_walk/walk.csv: the time, the view, what's held, the camera's and the body's
//    places and turns
//  - gone over, by what it was doing: the view's most turn in a frame (snap, no more than a stick turns it), its height over
//    the body (bob, dips), its most move against the body in a frame (jolt), a first person one's turn off its body's
//    heading and its look (sway)
//  - it found a block's corner clipped jumping turned the body, and the view, 20 degrees in a frame (impulses.c)
//  - over seeds, with a table: bash bsh/tools/camera_walk.sh
//  - run: bash bsh/tst.sh camera_walk
#define zox_tst_cw_views 2
#define zox_tst_cw_frames 600            // each view: 10 seconds, more ways by its seeds
#define zox_tst_cw_snap 5.0f             // degrees: the sticks turn a view 2 in a frame at most
#define zox_tst_cw_jolt 0.08f            // metres: a first person view's most move against its body in a frame
#define zox_tst_cw_reach 7              // blocks from its start it wanders before it heads back
enum { zox_tst_cw_stand, zox_tst_cw_walk, zox_tst_cw_run, zox_tst_cw_air, zox_tst_cw_crouch, zox_tst_cw_punch, zox_tst_cw_doing };
static const char* zox_tst_cw_names[zox_tst_cw_doing] = { "stand", "walk", "run", "air", "crouch", "punch" };

typedef struct {
    int frames;
    float sway;                 // radians: the most a first person view's turned off its body's heading and its look
    float snap;                 // radians: the view's most turn in a frame
    float low, high;            // metres: the view's height over the body
    float jolt;                 // metres: its most move against the body in a frame
} zox_tst_cw_stats;

static zox_tst_cw_stats zox_tst_cw_all[zox_tst_cw_views][zox_tst_cw_doing];
static int zox_tst_cw_stage = 0;
static int zox_tst_cw_view = 0;
static int zox_tst_cw_frame = 0;
static double zox_tst_cw_time = 0;
static uint zox_tst_cw_random = 0;
static int zox_tst_cw_left = 0;         // frames till its next pick
static float2 zox_tst_cw_stick, zox_tst_cw_look;
static byte zox_tst_cw_running = 0;
static float3 zox_tst_cw_start;
static FILE* zox_tst_cw_file = NULL;
static float3 zox_tst_cw_was_off;
static float4 zox_tst_cw_was_turn;
static byte zox_tst_cw_has_was = 0;
static double zox_tst_cw_travelled = 0;
static float3 zox_tst_cw_was_at;

// 0 to 1, its own numbers: the game's rolls don't move them
static float zox_tst_cw_roll(void) {
    zox_tst_cw_random = zox_tst_cw_random * 1664525u + 1013904223u;
    return (zox_tst_cw_random >> 8) / (float) 0x1000000;
}

static float zox_tst_cw_angle(float4 a, float4 b) {
    // from the turn between them: acos of a dot near 1 rounds to 0.0005 steps
    const float4 d = quaternion_rotate(quaternion_inverse(a), b);
    return 2 * atan2f(sqrtf(d.x * d.x + d.y * d.y + d.z * d.z), fabsf(d.w));
}

// bumps a block high about its ground, none where it stands
static void zox_tst_cw_ground(ecs* world, entity character) {
    const entity terrain = local_terrain;
    const int3 feet = zox_tst_auto_jump_feet(world, character, zox_getv(terrain, BlockScale));
    const int ground = terrain_voxel_at(world, terrain, int3_add(feet, int3_down));
    const int reach = zox_tst_cw_reach + 3;
    for (int x = -reach; x <= reach; x++) for (int z = -reach; z <= reach; z++) {
        const byte bump = abs(x) + abs(z) > 2 && zox_tst_cw_roll() < 0.12f;
        terrain_queue_voxel(world, terrain, (int3) { feet.x + x, feet.y - 1, feet.z + z }, ground, 0);
        for (int y = 0; y <= 4; y++) {
            terrain_queue_voxel(world, terrain, (int3) { feet.x + x, feet.y + y, feet.z + z }, bump && !y ? ground : 0, 0);
        }
    }
}

// what it holds next, and for how long
static void zox_tst_cw_pick(ecs* world, entity character) {
    zox_tst_cw_left = 15 + (int) (zox_tst_cw_roll() * 90);
    const float move = zox_tst_cw_roll(), look = zox_tst_cw_roll(), act = zox_tst_cw_roll();
    const float way = move < 0.6f ? (zox_tst_cw_roll() - 0.5f) * 1.2f : zox_tst_cw_roll() * 2 * M_PI;   // ahead mostly
    zox_tst_cw_stick = move < 0.15f ? float2_zero : (float2) { sinf(way), cosf(way) };
    zox_tst_cw_look = look < 0.4f ? float2_zero : (float2) { (zox_tst_cw_roll() - 0.5f) * 1.6f, (zox_tst_cw_roll() - 0.5f) * 0.8f };
    zox_tst_cw_running = zox_tst_cw_roll() < 0.4f;
    zox_tst_pad_held[zox_btn_a] = act < 0.15f;
    zox_tst_pad_held[zox_btn_rt] = act >= 0.15f && act < 0.3f;
    zox_tst_pad_held[zox_btn_left_stick_push] = act >= 0.3f && act < 0.4f;
    // too far out: ahead, turning to its start
    const float3 home = float3_sub(zox_tst_cw_start, zox_getv(character, Position3D));
    if (sqrtf(home.x * home.x + home.z * home.z) > zox_tst_cw_reach * zox_getv(local_terrain, BlockScale)) {
        const entity camera = zox_get_link(world, dbg_player, CameraLink);
        const float3 ahead = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
        const float turn = atan2f(home.x, home.z) - atan2f(ahead.x, ahead.z);
        zox_tst_cw_stick = (float2) { sinf(turn), cosf(turn) };     // the stick's x is left, as SDL's
        zox_tst_cw_look = float2_zero;
        zox_tst_cw_left = 40;
    }
}

static void zox_tst_cw_record(ecs* world, entity character, entity skeleton, entity camera) {
    const int view = zox_tst_cw_view;
    const float3 eye = zox_getv(camera, Position3D), body = zox_getv(skeleton, Position3D);
    const float4 turn = zox_getv(camera, Rotation3D), facing = zox_getv(skeleton, Rotation3D);
    const float3 velocity = zox_getv(character, Velocity3D);
    const float speed = sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);
    const float3 off = float4_rotate_float3(quaternion_inverse(facing), float3_sub(eye, body));     // on the body
    // first person: asked for, the body's heading and the look's pitch; the rest its bones'
    const float4 asked = view ? quaternion_identity : quaternion_rotate(facing, zox_getv(camera, LocalRotation3D));
    const float4 swayed = view ? turn : quaternion_rotate(quaternion_inverse(asked), turn);
    const double passed = zox_current_time - zox_getv(skeleton, SwingStart);
    const byte punching = zox_getv(skeleton, SwingStart) > 0 && passed < zox_getv(skeleton, SwingSpeed);
    const byte doing = zox_getv(skeleton, AirBlend) > 0.05f || zox_getv(skeleton, LandDip) > 0.05f ? zox_tst_cw_air :
        zox_getv(skeleton, CrouchBlend) > 0.02f ? zox_tst_cw_crouch : punching ? zox_tst_cw_punch :
        speed < 0.1f ? zox_tst_cw_stand : zox_getv(skeleton, RunBlend) > 0.5f ? zox_tst_cw_run : zox_tst_cw_walk;
    if (zox_tst_cw_file) {
        fprintf(zox_tst_cw_file, "%i,%i,%.4f,%s,%.2f,%.2f,%.2f,%.2f,%i,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.3f,%.3f,%.3f\n",
            view, zox_tst_cw_frame, zox_delta_time, zox_tst_cw_names[doing], zox_tst_pad_stick.x, zox_tst_pad_stick.y,
            zox_tst_pad_look.x, zox_tst_pad_look.y, zox_tst_cw_running, eye.x, eye.y, eye.z, turn.x, turn.y, turn.z, turn.w,
            body.x, body.y, body.z, facing.x, facing.y, facing.z, facing.w, off.x, off.y, off.z,
            view ? 0 : zox_tst_cw_angle(quaternion_identity, swayed), speed, velocity.y, zox_getv(skeleton, SwingPhase));
    }
    zox_tst_cw_stats* s = &zox_tst_cw_all[view][doing];
    if (!s->frames++) {
        s->low = s->high = off.y;
    }
    s->low = fminf(s->low, off.y);
    s->high = fmaxf(s->high, off.y);
    s->sway = fmaxf(s->sway, view ? 0 : zox_tst_cw_angle(quaternion_identity, swayed));
    if (zox_tst_cw_has_was) {
        s->snap = fmaxf(s->snap, zox_tst_cw_angle(zox_tst_cw_was_turn, turn));
        s->jolt = fmaxf(s->jolt, float3_distance(zox_tst_cw_was_off, float3_sub(eye, body)));
        zox_tst_cw_travelled += float3_distance(zox_tst_cw_was_at, body);
    }
    zox_tst_cw_was_turn = turn;
    zox_tst_cw_was_off = float3_sub(eye, body);     // the world's way: a third person body turns under its camera
    zox_tst_cw_was_at = body;
    zox_tst_cw_has_was = 1;
}

byte zox_tst_camera_walk_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_delta_time_override = 1.0 / 60.0;
    zox_delta_time_override_count = 2;
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    if (!zox_valid(skeleton) || !zox_valid(camera) || !zox_has(camera, LocalRotation3D)) {
        zox_tst_waiting = "the player's body and camera";
        return 0;
    }
    const double t = zox_current_time - zox_tst_cw_time;
    zox_tst_progress(zox_tst_cw_view * 100000 + zox_tst_cw_stage * 10000 + zox_tst_cw_frame + (int) (t * 10));
    if (zox_tst_cw_stage == 0) {
        const char* seed = getenv("zox_tst_seed");
        zox_tst_cw_random = (seed && seed[0] ? (uint) atoi(seed) : 666u) * 2654435761u + 1;
        zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
        spawn_device_button(world, prefab_zevice_button, zox_tst_pad, zox_btn_x, zox_btn_x);
        spawn_device_button(world, prefab_zevice_button, zox_tst_pad, zox_btn_left_stick_push, zox_btn_left_stick_push);
        spawn_zevice_stick(world, zox_tst_pad, zox_device_stick_right, zox_device_stick_right);
        zox_tst_cw_ground(world, character);
        zox_tst_cw_start = zox_getv(character, Position3D);
        auto_jump = 1;
        zox_tst_cw_file = fopen(zox_tst_path("walk.csv"), "w");
        if (zox_tst_cw_file) {
            fprintf(zox_tst_cw_file, "view,frame,dt,doing,stick_x,stick_y,look_x,look_y,run,eye_x,eye_y,eye_z,turn_x,turn_y,turn_z,turn_w,body_x,body_y,body_z,"
                "facing_x,facing_y,facing_z,facing_w,off_x,off_y,off_z,sway,speed,speed_y,phase\n");
        }
        zox_tst_cw_stage = 1;
        zox_tst_cw_time = zox_current_time;
        return 0;
    }
    if (zox_tst_cw_stage == 1) {
        zox_tst_waiting = "the gamepad's mode, standing";
        zox_tst_pad_stick = (float2) { 0, t < 0.1 ? 0.05f : 0 };
        if (t > 1.5) {
            zox_tst_cw_stage = 2;
            zox_tst_cw_frame = zox_tst_cw_left = zox_tst_cw_has_was = 0;
        }
        return 0;
    }
    zox_tst_waiting = zox_tst_cw_view ? "walking about in third person" : "walking about";
    zox_tst_cw_record(world, character, skeleton, camera);
    if (--zox_tst_cw_left <= 0) {
        zox_tst_cw_pick(world, character);
    } else if (zox_tst_cw_left % 15 == 0) {
        zox_tst_pad_held[zox_btn_a] = zox_tst_pad_held[zox_btn_left_stick_push] = 0;    // pressed, not held on
    }
    zox_tst_pad_stick = zox_tst_cw_stick;
    zox_tst_pad_look = zox_tst_cw_look;
    zox_tst_pad_held[zox_btn_x] = zox_tst_cw_running;
    if (++zox_tst_cw_frame < zox_tst_cw_frames) {
        return 0;
    }
    zox_tst_pad_stick = zox_tst_pad_look = float2_zero;
    memset(zox_tst_pad_held, 0, sizeof(zox_tst_pad_held));
    if (++zox_tst_cw_view < zox_tst_cw_views) {
        set_player_camera_mode(world, dbg_player, zox_camera_state_third_person);
        zox_getm(skeleton, CrouchState)->value = 0;
        zox_tst_cw_stage = 1;
        zox_tst_cw_time = zox_current_time;
        return 0;
    }
    if (zox_tst_cw_file) {
        fclose(zox_tst_cw_file);
    }
    auto_jump = 0;
    return 1;
}

void zox_tst_camera_walk_check(ecs* world) {
    (void) world;
    const float degrees = 180 / (float) M_PI;
    zox_tst_check(zox_tst_cw_file != NULL, "nowhere to write the walk");
    zox_tst_check(zox_tst_cw_travelled > 20, "it only went [%.1f]m", zox_tst_cw_travelled);
    for (int v = 0; v < zox_tst_cw_views; v++) {
        for (int d = 0; d < zox_tst_cw_doing; d++) {
            const zox_tst_cw_stats* s = &zox_tst_cw_all[v][d];
            zox_log("[tst] [metric] camera_walk: %s %s frames [%i] sway [%.2f] snap [%.2f] degrees, height [%.1f] to [%.1f]cm, jolt [%.2f]cm",
                v ? "third" : "first", zox_tst_cw_names[d], s->frames, s->sway * degrees, s->snap * degrees, s->low * 100,
                s->high * 100, s->jolt * 100);
            zox_tst_check(s->snap * degrees < zox_tst_cw_snap, "%s person, %s: the view snapped [%.2f] degrees in a frame", v ? "third" : "first",
                zox_tst_cw_names[d], s->snap * degrees);
            zox_tst_check(v || s->jolt < zox_tst_cw_jolt, "%s: the view jumped [%.2f]cm on its body in a frame", zox_tst_cw_names[d], s->jolt * 100);
        }
    }
}

void zox_tsts_camera_walk(ecs* world) {
    (void) world;
    zox_tst_add("camera_walk", zox_tst_camera_walk_ready, zox_tst_camera_walk_check, 180);
    zox_tst_set_game("camera_walk");
    zox_tst_set_setup("camera_walk", zox_tst_level_setup, 0);
}
