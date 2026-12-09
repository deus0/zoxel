/*
 * +------------------------------------------------------+
 * | Zox Module: Inputs                                   |
 * |                                                      |
 * |  Keyboard - Mouse - Touch - Gamepad - State          |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - defines base types for device handling
 *      - emulates state changes of physical devices
 *
 *  TODO:
 *
 *      - Refactor keyboard as a list of keys
 *      - If Device Disabled Detect Start/Connect inputs in another system
 *      - Use that state to connect a new device to a player
 *
 * */
const float bumper_button_cutoff = 0.98f;
const float joystick_min_cutoff = 0.08f;
// a stick's dead zone, round (of its length, 0 to 1): an old xbox controller's sticks rest a fifth off the middle (they
//  drifted with 0.08 an axis), past it scaled from 0 so it doesn't jump (stick_deadzone)
float gamepad_stick_deadzone = 0.2f;
#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

// a test run (--tst) reads no real keyboard (zox_keyboard_fake)
void process_arguments_inputs(ecs* world, char* args[], int count) {
    (void) world;
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--tst") == 0) {
            zox_keyboard_fake = 1;
        }
    }
}

static void inputs_boot_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        inputs_settings(world, it->entities[i]);
    }
}

void process_launch_inputs(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "inputs"), argv)) {
            process_arguments_inputs(world, argv, 3);
        }
    }
}

void import_inputs(ecs* world) {
    zox_module(inputs);
    zox_components_inputs(world);
    zox_systems_input(world);
    add_hook_spawn_prefabs(spawn_prefabs_inputs);
    inputs_settings_events(world);
    zox_on_add(inputs_boot_event, [none] core.Booted);
    spawn_launch_arg(world, zox_lookup(world, "inputs"), "--tst");
    zox_on_add(process_launch_inputs, [none] args.ArgInvoke);
#ifdef zox_tests
    zox_tsts_inputs(world);
#endif
}
