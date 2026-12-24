// tst: walk_bob, walking the head bobs once a step, smoothly: down and up; the first person camera on it takes a part
//  - the camera's bob walking, then running (head_camera_bob, head_camera.c): the whole of it was too strong
//  - the body bobs over its stance foot (arm_control.c); the lifted swinging knee counted in it made two bumps a step
//      (walking felt shaky)
//  - on the test level, a gamepad's stick ahead for a few seconds; the head's height over the body each frame, its
//      turns (down to up, up to down) against the steps (SwingPhase, a step a half cycle), and how far it bobs
//  - run: bash bsh/tst.sh walk_bob
#define zox_tst_bob_settle 1.0      // seconds walking before it's measured
#define zox_tst_bob_measure 3.0
#define zox_tst_bob_view_most 0.013f    // metres the view may bob
int zox_tst_bob_stage = 0;
double zox_tst_bob_time = 0;
float zox_tst_bob_last = 0, zox_tst_bob_way = 0;    // the furthest it went its way, up 1 or down -1
float zox_tst_bob_min = 999, zox_tst_bob_max = -999;
float zox_tst_bob_phase_last = 0, zox_tst_bob_phase_total = 0;     // the phase walked (it wraps round)
float zox_tst_bob_view_min[2] = { 999, 999 }, zox_tst_bob_view_max[2] = { -999, -999 };   // the camera's, walking, running
float zox_tst_bob_ran = 0;          // the least RunBlend measured running
int zox_tst_bob_turns = 0, zox_tst_bob_samples = 0;

byte zox_tst_walk_bob_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    if (!zox_valid(skeleton) || !zox_has(skeleton, SwingPhase)) {
        zox_tst_waiting = "the player's skeleton";
        return 0;
    }
    const double t = zox_current_time - zox_tst_bob_time;
    zox_tst_progress(zox_tst_bob_stage * 100 + t * 10);
    if (zox_tst_bob_stage == 0) {
        zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
        spawn_device_button(world, prefab_zevice_button, zox_tst_pad, zox_btn_x, 6);
        zox_tst_bob_stage = 1;
        zox_tst_bob_time = zox_current_time;
        return 0;
    }
    if (zox_tst_bob_stage == 1) {
        // the stick touched, so the gamepad's the player's device (its first input switches to it, unseen)
        zox_tst_waiting = "the gamepad's mode";
        zox_tst_pad_stick = (float2) { 0, t < 0.1 ? 0.05f : 0 };
        if (t > 0.5) {
            zox_tst_bob_stage = 2;
            zox_tst_bob_time = zox_current_time;
        }
        return 0;
    }
    const byte running = zox_tst_bob_stage == 3;
    zox_tst_waiting = running ? "running" : "walking";
    zox_tst_pad_held[zox_btn_x] = running;
    zox_tst_pad_stick = (float2) { 0, 1 };
    if (t < zox_tst_bob_settle) {
        return 0;
    }
    const entity camera = zox_tst_head_camera(world, skeleton);
    if (zox_valid(camera)) {
        const float view = zox_getv(camera, Position3D).y - zox_getv(skeleton, Position3D).y;
        zox_tst_bob_view_min[running] = fminf(zox_tst_bob_view_min[running], view);
        zox_tst_bob_view_max[running] = fmaxf(zox_tst_bob_view_max[running], view);
    }
    if (running) {
        const float run = zox_getv(skeleton, RunBlend);
        zox_tst_bob_ran = zox_tst_bob_ran ? fminf(zox_tst_bob_ran, run) : run;
        if (t < zox_tst_bob_settle + zox_tst_bob_measure) {
            return 0;
        }
        zox_tst_pad_held[zox_btn_x] = 0;
        zox_tst_pad_stick = float2_zero;
        return 1;
    }
    const float head = zox_tst_crouch_head(world, character);
    const float phase = zox_getv(skeleton, SwingPhase);
    if (zox_tst_bob_samples) {
        float step = phase - zox_tst_bob_phase_last;
        while (step < -M_PI) step += 2 * M_PI;
        while (step > M_PI) step -= 2 * M_PI;
        zox_tst_bob_phase_total += fabsf(step);
        // a turn: the head 1mm back from the furthest it went its way (a frame's own move, 0.1mm of it as the feet
        //  pass, counted more turns the faster the frames)
        const float delta = head - zox_tst_bob_last;
        if (delta * zox_tst_bob_way > 0) {
            zox_tst_bob_last = head;
        } else if (fabsf(delta) > 0.001f) {
            zox_tst_bob_turns += zox_tst_bob_way != 0;
            zox_tst_bob_way = delta > 0 ? 1 : -1;
            zox_tst_bob_last = head;
        }
    } else {
        zox_tst_bob_last = head;
    }
    zox_tst_bob_phase_last = phase;
    zox_tst_bob_min = fminf(zox_tst_bob_min, head);
    zox_tst_bob_max = fmaxf(zox_tst_bob_max, head);
    zox_tst_bob_samples++;
    if (t < zox_tst_bob_settle + zox_tst_bob_measure) {
        return 0;
    }
    zox_tst_bob_stage = 3;
    zox_tst_bob_time = zox_current_time;
    return 0;
}

void zox_tst_walk_bob_check(ecs* world) {
    (void) world;
    const float steps = zox_tst_bob_phase_total / (float) M_PI;
    const float bob = zox_tst_bob_max - zox_tst_bob_min;
    zox_log("[tst] walk_bob: [%.1f] steps over [%i] frames, the head turned [%i] times, bobbed [%.1f]cm",
        steps, zox_tst_bob_samples, zox_tst_bob_turns, bob * 100);
    zox_tst_check(steps > 3, "only [%.1f] steps walked", steps);
    // down and up once a step (two turns), a turn or two spare at the ends
    zox_tst_check(zox_tst_bob_turns <= 2 * steps + 2, "the head turned [%i] times in [%.1f] steps, more than down and up once each",
        zox_tst_bob_turns, steps);
    zox_tst_check(bob > 0.005f && bob < 0.06f, "the head bobbed [%.1f]cm", bob * 100);
    const float walked = zox_tst_bob_view_max[0] - zox_tst_bob_view_min[0];
    const float ran = zox_tst_bob_view_max[1] - zox_tst_bob_view_min[1];
    zox_log("[tst] [metric] walk_bob: the view bobbed [%.2f]cm walking, [%.2f]cm running (run [%.2f])", walked * 100,
        ran * 100, zox_tst_bob_ran);
    zox_tst_check(zox_tst_bob_ran > 0.5f, "it never ran [%.2f]", zox_tst_bob_ran);
    zox_tst_check(walked > 0.002f && walked < zox_tst_bob_view_most, "walking the view bobbed [%.2f]cm", walked * 100);
    zox_tst_check(ran > 0.002f && ran < zox_tst_bob_view_most, "running the view bobbed [%.2f]cm", ran * 100);
}

void zox_tsts_walk_bob(ecs* world) {
    zox_tst_add("walk_bob", zox_tst_walk_bob_ready, zox_tst_walk_bob_check, 60);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("walk_bob");
    zox_tst_set_setup("walk_bob", zox_tst_level_setup, 0);
}
