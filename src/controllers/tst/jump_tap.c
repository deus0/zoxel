// tst: jump_tap, the jump key held or tapped, a player jumps (controllers3/sys/jump.c, characters/jump/sys/jump_state.c)
//  - on the test level, space down on its keyboard:
//  - held, at 240 frames a second: it leaves the ground (its crouch began again and again)
//  - a frame's tap standing, and another falling, a moment before it lands: it jumps, and again (the tap it couldn't jump
//    on that frame was lost)
//  - a tap at its jump's top is too early: it stays landed
//  - run: bash bsh/tst.sh jump_tap
#define zox_tst_jt_early 0.2f       // metres over its ground, tapped falling: about 50ms before it lands
#define zox_tst_jt_rise 0.5f        // metres, a jump
enum { zox_tst_jt_stand, zox_tst_jt_hold, zox_tst_jt_land, zox_tst_jt_tap, zox_tst_jt_again, zox_tst_jt_land2, zox_tst_jt_high,
    zox_tst_jt_wait, zox_tst_jt_done };
static int zox_tst_jt_stage = 0;
static double zox_tst_jt_time = 0;
static float zox_tst_jt_ground = 0, zox_tst_jt_top = 0;
static byte zox_tst_jt_landed = 0;

static byte zox_tst_jt_next(void) {
    zox_tst_jt_stage++;
    zox_tst_jt_time = zox_current_time;
    zox_tst_jt_top = zox_tst_jt_landed = 0;
    return 0;
}

static void zox_tst_jt_key(ecs* world, byte held) {
    entity devices[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, dbg_player, devices, zox_children_capacity, zox_id(Device));
    for (uint i = 0; i < count; i++) {
        if (zox_has(devices[i], Keyboard)) {
            keyboard_set_key(world, keyboard_get_key(world, devices[i], zox_key_space), held);
        }
    }
}

byte zox_tst_jump_tap_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const float up = zox_getv(character, Position3D).y - zox_tst_jt_ground;
    const float speed = zox_getv(character, Velocity3D).y;
    const double t = zox_current_time - zox_tst_jt_time;
    const byte falling = speed < 0 && zox_tst_jt_top > zox_tst_jt_rise;
    byte held = 0, next = 0;
    zox_tst_progress(zox_tst_jt_stage * 1000 + (int) (t * 10));
    zox_tst_jt_top = fmaxf(zox_tst_jt_top, up);
    switch (zox_tst_jt_stage) {
        case zox_tst_jt_stand:
            zox_tst_waiting = "the player to stand";
            zox_keyboard_fake = 1;
            auto_jump = 0;
            zox_tst_jt_ground = zox_getv(character, Position3D).y;
            held = t > 1 && t < 1.1;     // the keyboard's mode, its first press
            next = t > 3 && zox_getv(character, CanJump);
            break;
        case zox_tst_jt_hold:
            zox_tst_waiting = "a held key's jump";
            zox_delta_time_override = 1.0 / 240.0;
            zox_delta_time_override_count = 2;
            held = 1;
            next = falling || t > 12;    // its clock's 240 frames a second, slower than ours on a busy computer
            if (next) {
                zox_tst_check(falling, "held at 240 frames a second it rose [%.2f]m", zox_tst_jt_top);
            }
            break;
        case zox_tst_jt_land:
        case zox_tst_jt_land2:
            zox_tst_waiting = "it to land";
            next = t > 1 && zox_getv(character, CanJump);
            held = next;                 // tapped, for the stage after
            break;
        case zox_tst_jt_tap:
            zox_tst_waiting = "a tap's jump";
            next = (falling && up < zox_tst_jt_early) || t > 3;
            held = next;
            if (next) {
                zox_tst_check(falling, "tapped standing it rose [%.2f]m", zox_tst_jt_top);
            }
            break;
        case zox_tst_jt_again:
            zox_tst_waiting = "a jump by a tap before it landed";
            next = falling || t > 3;
            if (next) {
                zox_tst_check(falling, "tapped just before it landed it rose [%.2f]m", zox_tst_jt_top);
            }
            break;
        case zox_tst_jt_high:
            zox_tst_waiting = "its jump's top";
            next = falling || t > 3;
            held = next;
            break;
        case zox_tst_jt_wait:
            zox_tst_waiting = "it landed, no jump";
            if (!zox_tst_jt_landed) {
                zox_tst_jt_top = 0;
                zox_tst_jt_landed = zox_getv(character, Grounded) == ground_state_grounded;
            }
            next = t > 2;
            if (next) {
                zox_tst_check(zox_tst_jt_landed && zox_tst_jt_top < 0.1f, "tapped at a jump's top it jumped again [%.2f]m", zox_tst_jt_top);
            }
            break;
    }
    zox_tst_jt_key(world, held);
    if (next) {
        zox_tst_jt_next();
    }
    return zox_tst_jt_stage == zox_tst_jt_done;
}

void zox_tst_jump_tap_check(ecs* world) {
    (void) world;
    zox_keyboard_fake = 0;
    zox_tst_check(zox_tst_jt_stage == zox_tst_jt_done, "it stopped at stage [%i]", zox_tst_jt_stage);
}

void zox_tsts_jump_tap(ecs* world) {
    (void) world;
    zox_tst_add("jump_tap", zox_tst_jump_tap_ready, zox_tst_jump_tap_check, 90);
    zox_tst_set_game("jump_tap");
    zox_tst_set_setup("jump_tap", zox_tst_level_setup, 0);
}
