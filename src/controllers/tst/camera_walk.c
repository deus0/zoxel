// manual test: camera_walk, a player walks every way there is, the camera recorded every frame and gone over
//  - on the test level, bumps a block high and walls 3 on a map about it (zox_tst_cw_map), a gamepad's sticks and buttons
//    held: standing and 8 ways, by walking, running, jumping, crouching and punching, by looking left, ahead and right,
//    each a third of a second; in first person (camera_walk) or third (camera_walk_third)
//  - nothing's random, a frame's 1/60s (zox_tst_fps): the same moves in the same order each run. Its path still differs some,
//    what the game times by the clock (a punch) isn't held to those frames
//  - every frame to tst/controllers/camera_walk/walk.csv: the time, the view, what's held, the camera's and the body's
//    places and turns
//  - its start is on a corner of 4 chunks, it goes back and forth over their edges
//  - gone over, by what it was doing: the view's most turn in a frame (snap, no more than a stick turns it), its height over
//    the body (bob, dips), its most move against the body in a frame (jolt), a first person one's turn off its body's
//    heading and its look (sway)
//  - camera_walk_hitch: first person, a frame of 50ms every 37th, a lag spike in every move sooner or later; a turn and a
//    move are held to their frame's length, three times a 60th's there
//  - where the view turned most in a frame it says which, its length and how long it really took (a computer's own hitch)
//  - it found a block's corner clipped jumping turned the body, and the view, 20 degrees in a frame (impulses.c), and
//    two walls at once 37 (squeeze.c)
//  - both views, with a table: bash bsh/tests/camera_walk.sh
//  - run: bash bsh/tst.sh camera_walk (or camera_walk_third, camera_walk_hitch)
#define zox_tst_cw_leg (1 / 3.0)        // seconds a combination's held
#define zox_tst_cw_ways 9               // standing and 8 directions
#define zox_tst_cw_looks 3
#define zox_tst_cw_map_size 8
#define zox_tst_cw_snap 5.0f             // degrees: the sticks turn a view 2 in a frame at most
#define zox_tst_cw_jolt 0.08f            // metres: a first person view's most move against its body in a frame
#define zox_tst_cw_hitch_every 37       // frames, no divisor of a combination's 20
#define zox_tst_cw_hitch (1 / 20.0)     // seconds
#define zox_tst_cw_reach 4              // blocks from its start, further it heads back before its next: over the chunks' corner there
enum { zox_tst_cw_stand, zox_tst_cw_walk, zox_tst_cw_run, zox_tst_cw_air, zox_tst_cw_crouch, zox_tst_cw_punch, zox_tst_cw_doing };
static const char* zox_tst_cw_names[zox_tst_cw_doing] = { "stand", "walk", "run", "air", "crouch", "punch" };
enum { zox_tst_cw_act_walk, zox_tst_cw_act_run, zox_tst_cw_act_jump, zox_tst_cw_act_crouch, zox_tst_cw_act_punch, zox_tst_cw_acts };
// eighths of a turn, each after its opposite, so it stays about its start; -1 stands
static const int zox_tst_cw_way[zox_tst_cw_ways] = { -1, 0, 4, 1, 5, 2, 6, 3, 7 };
// the ground, over and over: 1 a block high, # a wall of 3; a corner, two touching at theirs, a gap a block wide
static const char* zox_tst_cw_map[zox_tst_cw_map_size] = {
    "........",
    ".##...1.",
    ".#....1.",
    "....#...",
    "...#....",
    ".1....#.",
    "......1.",
    "..#.#...",
};

typedef struct {
    int frames;
    float sway;                 // radians: the most a first person view's turned off its body's heading and its look
    float snap;                 // radians: the view's most turn in a frame, a 60th of a second's worth
    int snap_frame;             // which that was
    float snap_length, snap_real;   // seconds: the frame's, and what it took by the clock
    float low, high;            // metres: the view's height over the body
    float jolt;                 // metres: its most move against the body in a frame
} zox_tst_cw_stats;

static zox_tst_cw_stats zox_tst_cw_all[zox_tst_cw_doing];
static int zox_tst_cw_stage = 0;
static int zox_tst_cw_view = 0;        // 0 first person, 1 third
static int zox_tst_cw_frame = 0;
static double zox_tst_cw_time = 0;
static byte zox_tst_cw_hitches = 0;
static double zox_tst_cw_step = 1 / 60.0;     // seconds, a frame that's no hitch
static double zox_tst_cw_was_dt = 0, zox_tst_cw_was_clock = 0;
static int zox_tst_cw_left = 0;         // frames till its next combination
static int zox_tst_cw_combo = 0;
static byte zox_tst_cw_homed = 0;       // it headed back before this one already
static byte zox_tst_cw_act = 0;
static float2 zox_tst_cw_stick, zox_tst_cw_look;
static float3 zox_tst_cw_start;
static FILE* zox_tst_cw_file = NULL;
static float3 zox_tst_cw_was_off;
static float4 zox_tst_cw_was_turn;
static byte zox_tst_cw_has_was = 0;
static double zox_tst_cw_travelled = 0;
static float3 zox_tst_cw_was_at;
static int zox_tst_cw_crossed = 0;      // from a chunk into another

static float zox_tst_cw_angle(float4 a, float4 b) {
    // from the turn between them: acos of a dot near 1 rounds to 0.0005 steps
    const float4 d = quaternion_rotate(quaternion_inverse(a), b);
    return 2 * atan2f(sqrtf(d.x * d.x + d.y * d.y + d.z * d.z), fabsf(d.w));
}

// bumps a block high and walls about its ground, none where it stands
static void zox_tst_cw_ground(ecs* world, entity character) {
    const entity terrain = local_terrain;
    const int3 feet = zox_tst_auto_jump_feet(world, character, zox_getv(terrain, BlockScale));
    const int ground = terrain_voxel_at(world, terrain, int3_add(feet, int3_down));
    const int reach = zox_tst_cw_reach + 6;
    for (int x = -reach; x <= reach; x++) for (int z = -reach; z <= reach; z++) {
        const char at = zox_tst_cw_map[(z + zox_tst_cw_map_size * 4) % zox_tst_cw_map_size][(x + zox_tst_cw_map_size * 4) % zox_tst_cw_map_size];
        const int bump = abs(x) + abs(z) <= 2 ? 0 : at == '1' ? 1 : at == '#' ? 3 : 0;
        terrain_queue_voxel(world, terrain, (int3) { feet.x + x, feet.y - 1, feet.z + z }, ground, 0);
        for (int y = 0; y <= 4; y++) {
            terrain_queue_voxel(world, terrain, (int3) { feet.x + x, feet.y + y, feet.z + z }, y < bump ? ground : 0, 0);
        }
    }
}

// holds its next combination, 0 once it's been through them all
static byte zox_tst_cw_next(ecs* world, entity character) {
    zox_tst_cw_left = (int) (zox_tst_cw_leg / zox_tst_cw_step + 0.5);
    // too far out: ahead, turning to its start, once
    const float3 home = float3_sub(zox_tst_cw_start, zox_getv(character, Position3D));
    const float reach = zox_tst_cw_reach * zox_getv(local_terrain, BlockScale);
    if (!zox_tst_cw_homed && sqrtf(home.x * home.x + home.z * home.z) > reach) {
        const entity camera = zox_get_link(world, dbg_player, CameraLink);
        const float3 ahead = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
        const float turn = atan2f(home.x, home.z) - atan2f(ahead.x, ahead.z);
        zox_tst_cw_stick = (float2) { sinf(turn), cosf(turn) };     // the stick's x is left, as SDL's
        zox_tst_cw_look = float2_zero;
        zox_tst_cw_act = zox_tst_cw_act_walk;
        zox_tst_cw_homed = 1;
        zox_tst_cw_left *= 2;
        return 1;
    }
    const int combo = zox_tst_cw_combo++;
    if (combo == zox_tst_cw_acts * zox_tst_cw_looks * zox_tst_cw_ways) {
        return 0;
    }
    const int eighth = zox_tst_cw_way[combo % zox_tst_cw_ways];
    const float way = eighth * (float) M_PI / 4;
    zox_tst_cw_stick = eighth < 0 ? float2_zero : (float2) { sinf(way), cosf(way) };
    zox_tst_cw_look = (float2) { (combo / zox_tst_cw_ways % zox_tst_cw_looks - 1) * 0.8f, 0 };
    zox_tst_cw_act = combo / (zox_tst_cw_ways * zox_tst_cw_looks);
    zox_tst_cw_homed = 0;
    return 1;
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
    const double real = zox_tst_cw_was_clock ? zox_current_time - zox_tst_cw_was_clock : 0;
    zox_tst_cw_was_clock = zox_current_time;
    if (zox_tst_cw_file) {
        fprintf(zox_tst_cw_file, "%i,%i,%.4f,%s,%.2f,%.2f,%.2f,%.2f,%i,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.3f,%.3f,%.3f,%i,%i,%i,%i,%i,%.4f,%.4f,%.4f,%.4f\n",
            view, zox_tst_cw_frame, zox_delta_time, zox_tst_cw_names[doing], zox_tst_pad_stick.x, zox_tst_pad_stick.y,
            zox_tst_pad_look.x, zox_tst_pad_look.y, zox_tst_cw_act == zox_tst_cw_act_run, eye.x, eye.y, eye.z, turn.x, turn.y, turn.z, turn.w,
            body.x, body.y, body.z, facing.x, facing.y, facing.z, facing.w, off.x, off.y, off.z,
            view ? 0 : zox_tst_cw_angle(quaternion_identity, swayed), speed, velocity.y, zox_getv(skeleton, SwingPhase),
            zox_getv(character, Grounded), zox_getv(character, JumpState), zox_getv(character, CanJump), zox_getv(character, LandState), zox_tst_pad_held[zox_btn_a],
            zox_getv(character, Omega3D).x, zox_getv(character, Omega3D).y, zox_getv(character, Omega3D).z, real);
    }
    zox_tst_cw_stats* s = &zox_tst_cw_all[doing];
    if (!s->frames++) {
        s->low = s->high = off.y;
    }
    s->low = fminf(s->low, off.y);
    s->high = fmaxf(s->high, off.y);
    s->sway = fmaxf(s->sway, view ? 0 : zox_tst_cw_angle(quaternion_identity, swayed));
    if (zox_tst_cw_has_was) {
        // the time read here may be the frame's before or this one's: the longer, in 60ths
        const float length = (float) fmax(1, fmax(zox_delta_time, zox_tst_cw_was_dt) * 60);
        const float snap = zox_tst_cw_angle(zox_tst_cw_was_turn, turn) / length;
        if (snap > s->snap) {
            s->snap = snap;
            s->snap_frame = zox_tst_cw_frame;
            s->snap_length = length / 60;
            s->snap_real = (float) real;
        }
        s->jolt = fmaxf(s->jolt, float3_distance(zox_tst_cw_was_off, float3_sub(eye, body)) / length);
        zox_tst_cw_travelled += float3_distance(zox_tst_cw_was_at, body);
        const float scale = zox_getv(local_terrain, BlockScale);
        const byte depth = zox_getv(local_terrain, NodeDepth);
        zox_tst_cw_crossed += !int3_equals(block_position_to_chunk_position(real_position_to_block_position(zox_tst_cw_was_at, scale), depth),
            block_position_to_chunk_position(real_position_to_block_position(body, scale), depth));
    }
    zox_tst_cw_was_dt = zox_delta_time;
    zox_tst_cw_was_turn = turn;
    zox_tst_cw_was_off = float3_sub(eye, body);     // the world's way: a third person body turns under its camera
    zox_tst_cw_was_at = body;
    zox_tst_cw_has_was = 1;
}

byte zox_tst_camera_walk_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const char* fps = getenv("zox_tst_fps");
    zox_tst_cw_step = 1.0 / (fps ? atof(fps) : 60.0);
    const byte hitch = zox_tst_cw_hitches && zox_tst_cw_stage == 2 && zox_tst_cw_frame % zox_tst_cw_hitch_every == zox_tst_cw_hitch_every - 1;
    zox_delta_time_override = hitch ? zox_tst_cw_hitch : zox_tst_cw_step;
    zox_delta_time_override_count = 2;
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    if (!zox_valid(skeleton) || !zox_valid(camera) || !zox_has(camera, LocalRotation3D)) {
        zox_tst_waiting = "the player's body and camera";
        return 0;
    }
    const double t = zox_current_time - zox_tst_cw_time;
    zox_tst_progress(zox_tst_cw_stage * 10000 + zox_tst_cw_frame + (int) (t * 10));
    if (zox_tst_cw_stage == 0) {
        zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
        spawn_device_button(world, prefab_zevice_button, zox_tst_pad, zox_btn_x, zox_btn_x);
        spawn_device_button(world, prefab_zevice_button, zox_tst_pad, zox_btn_left_stick_push, zox_btn_left_stick_push);
        spawn_zevice_stick(world, zox_tst_pad, zox_device_stick_right, zox_device_stick_right);
        zox_tst_cw_ground(world, character);
        if (zox_tst_cw_view) {
            set_player_camera_mode(world, dbg_player, zox_camera_state_third_person);
        }
        zox_tst_cw_start = zox_getv(character, Position3D);
        auto_jump = 1;
        zox_tst_cw_file = fopen(zox_tst_path("walk.csv"), "w");
        if (zox_tst_cw_file) {
            fprintf(zox_tst_cw_file, "view,frame,dt,doing,stick_x,stick_y,look_x,look_y,run,eye_x,eye_y,eye_z,turn_x,turn_y,turn_z,turn_w,body_x,body_y,body_z,"
                "facing_x,facing_y,facing_z,facing_w,off_x,off_y,off_z,sway,speed,speed_y,phase,ground,jump,can,land,a,ox,oy,oz,real\n");
        }
        zox_tst_cw_stage = 1;
        zox_tst_cw_time = zox_current_time;
        return 0;
    }
    if (zox_tst_cw_stage == 1) {
        zox_tst_waiting = "the gamepad's mode, standing";
        zox_tst_pad_stick = (float2) { 0, zox_tst_cw_frame < 6 ? 0.05f : 0 };
        if (++zox_tst_cw_frame > 90) {
            zox_tst_cw_stage = 2;
            zox_tst_cw_frame = zox_tst_cw_left = zox_tst_cw_has_was = 0;
        }
        return 0;
    }
    zox_tst_waiting = zox_tst_cw_view ? "walking about in third person" : "walking about";
    zox_tst_cw_record(world, character, skeleton, camera);
    zox_tst_cw_frame++;
    if (--zox_tst_cw_left > 0 || zox_tst_cw_next(world, character)) {
        const byte pressed = zox_tst_cw_left * zox_tst_cw_step > zox_tst_cw_leg / 4;     // let go before its next
        const byte crouched = zox_getv(skeleton, CrouchState) != 0;
        zox_tst_pad_stick = zox_tst_cw_stick;
        zox_tst_pad_look = zox_tst_cw_look;
        zox_tst_pad_held[zox_btn_x] = zox_tst_cw_act == zox_tst_cw_act_run;
        zox_tst_pad_held[zox_btn_a] = zox_tst_cw_act == zox_tst_cw_act_jump && pressed;
        zox_tst_pad_held[zox_btn_rt] = zox_tst_cw_act == zox_tst_cw_act_punch && pressed;
        zox_tst_pad_held[zox_btn_left_stick_push] = pressed && crouched != (zox_tst_cw_act == zox_tst_cw_act_crouch);   // toggles
        return 0;
    }
    zox_tst_pad_stick = zox_tst_pad_look = float2_zero;
    memset(zox_tst_pad_held, 0, sizeof(zox_tst_pad_held));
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
    zox_tst_check(zox_tst_cw_travelled > 10, "it only went [%.1f]m", zox_tst_cw_travelled);
    zox_log("[tst] [metric] camera_walk: went [%.1f]m, into another chunk [%i] times", zox_tst_cw_travelled, zox_tst_cw_crossed);
    zox_tst_check(zox_tst_cw_crossed > 0, "it never crossed into another chunk");
    for (int d = 0; d < zox_tst_cw_doing; d++) {
        const zox_tst_cw_stats* s = &zox_tst_cw_all[d];
        zox_log("[tst] [metric] camera_walk: %s %s frames [%i] sway [%.2f] snap [%.2f] degrees, height [%.1f] to [%.1f]cm, jolt [%.2f]cm",
            zox_tst_cw_view ? "third" : "first", zox_tst_cw_names[d], s->frames, s->sway * degrees, s->snap * degrees, s->low * 100,
            s->high * 100, s->jolt * 100);
        zox_log("[tst] [metric] camera_walk: %s its most turn on frame [%i], [%.0f]ms long, [%.0f]ms by the clock", zox_tst_cw_names[d],
            s->snap_frame, s->snap_length * 1000, s->snap_real * 1000);
        zox_tst_check(s->frames > 0, "it never did: %s", zox_tst_cw_names[d]);
        zox_tst_check(s->snap * degrees < zox_tst_cw_snap, "%s: the view snapped [%.2f] degrees in a frame", zox_tst_cw_names[d],
            s->snap * degrees);
        zox_tst_check(zox_tst_cw_view || s->jolt < zox_tst_cw_jolt, "%s: the view jumped [%.2f]cm on its body in a frame",
            zox_tst_cw_names[d], s->jolt * 100);
    }
}

byte zox_tst_camera_walk_third_ready(ecs* world) {
    zox_tst_cw_view = 1;
    return zox_tst_camera_walk_ready(world);
}

byte zox_tst_camera_walk_hitch_ready(ecs* world) {
    zox_tst_cw_hitches = 1;
    return zox_tst_camera_walk_ready(world);
}

void zox_tsts_camera_walk(ecs* world) {
    (void) world;
    zox_tst_add("camera_walk", zox_tst_camera_walk_ready, zox_tst_camera_walk_check, 600);
    zox_tst_set_manual("camera_walk");           // bsh/tests/camera_walk.sh
    zox_tst_set_setup("camera_walk", zox_tst_level_setup, 0);
    zox_tst_add("camera_walk_third", zox_tst_camera_walk_third_ready, zox_tst_camera_walk_check, 600);
    zox_tst_set_manual("camera_walk_third");
    zox_tst_set_setup("camera_walk_third", zox_tst_level_setup, 0);
    zox_tst_add("camera_walk_hitch", zox_tst_camera_walk_hitch_ready, zox_tst_camera_walk_check, 600);
    zox_tst_set_manual("camera_walk_hitch");
    zox_tst_set_setup("camera_walk_hitch", zox_tst_level_setup, 0);
}
