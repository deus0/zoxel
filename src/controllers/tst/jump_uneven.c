// tst: jump_uneven, a jump's as high whatever its frames' lengths (characters/jump/sys/force.c)
//  - on the test level, a jump at a steady 60 frames a second, then others with a frame of 50ms, a hitch, on each frame
//    from its crouch's end till it's pushed off: none a tenth higher than the steady one (its push was worked out by a
//    frame's length and given over the next's: a hitch multiplied it, 2.14m for 1.12), nor a quarter lower (pushed off over
//    the hitch itself it's 0.91m: the ground still drags it that frame)
//  - run: bash bsh/tst.sh jump_uneven
#define zox_tst_ju_jumps 8
#define zox_tst_ju_hitch 5      // the frame of the first hitch, a jump's crouch is 6 at 60 a second
static int zox_tst_ju_jump = 0, zox_tst_ju_frames = 0;
static double zox_tst_ju_time = 0;
static float zox_tst_ju_ground = 0, zox_tst_ju_tops[zox_tst_ju_jumps];

byte zox_tst_jump_uneven_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const byte jumping = zox_tst_ju_frames > 0;
    zox_tst_waiting = "a jump and its landing";
    zox_tst_progress(zox_tst_ju_jump * 1000 + zox_tst_ju_frames);
    auto_jump = 0;
    if (!zox_tst_ju_time) {
        zox_tst_ju_time = zox_current_time;
    }
    const byte hitch = zox_tst_ju_jump && zox_tst_ju_frames == zox_tst_ju_hitch + zox_tst_ju_jump - 1;
    zox_delta_time_override = hitch ? 1 / 20.0 : 1 / 60.0;
    zox_delta_time_override_count = 2;
    if (!jumping) {
        if (zox_current_time - zox_tst_ju_time > 1.5 && zox_getv(character, CanJump)) {
            zox_tst_ju_ground = zox_getv(character, Position3D).y;
            zox_setv(character, JumpState, jump_state_trigger);
            zox_tst_ju_frames = 1;
        }
        return 0;
    }
    zox_tst_ju_frames++;
    float* top = &zox_tst_ju_tops[zox_tst_ju_jump];
    *top = fmaxf(*top, zox_getv(character, Position3D).y - zox_tst_ju_ground);
    if (zox_tst_ju_frames > 40 && zox_getv(character, CanJump)) {
        zox_tst_ju_frames = zox_tst_ju_time = 0;
        zox_tst_ju_jump++;
    }
    return zox_tst_ju_jump == zox_tst_ju_jumps;
}

void zox_tst_jump_uneven_check(ecs* world) {
    (void) world;
    const float steady = zox_tst_ju_tops[0];
    zox_tst_check(steady > 0.5f, "a steady jump rose [%.2f]m", steady);
    for (int i = 1; i < zox_tst_ju_jumps; i++) {
        zox_log("[tst] [metric] jump_uneven hitch on frame [%i] rose [%.2f]m, steady [%.2f]m", zox_tst_ju_hitch + i - 1, zox_tst_ju_tops[i], steady);
        zox_tst_check(zox_tst_ju_tops[i] < steady * 1.1f && zox_tst_ju_tops[i] > steady * 0.75f, "with a hitch on frame [%i] it rose [%.2f]m, steady [%.2f]m",
            zox_tst_ju_hitch + i - 1, zox_tst_ju_tops[i], steady);
    }
}

void zox_tsts_jump_uneven(ecs* world) {
    (void) world;
    zox_tst_add("jump_uneven", zox_tst_jump_uneven_ready, zox_tst_jump_uneven_check, 90);
    zox_tst_set_game("jump_uneven");
    zox_tst_set_setup("jump_uneven", zox_tst_level_setup, 0);
}
