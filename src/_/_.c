#include "../defines.c"
#ifdef zox_debug
    #ifndef zox_safety_checks
        #define zox_safety_checks
    #endif
#endif
#include "../includes.c"

/*
 * +----------------------------------------------------------+
 * | Zox Module: _                   -The Lowest of the Lows- |
 * |                                                          |
 * |  Flecs | Types | Time | Logs | Generics                  |
 * |                                                          |
 * +----------------------------------------------------------+
 */
#include "fun/logs.c"
#include "dat/_.c"
#include "flecs/_.c"
#include "time/com/_.c"     // systems' times: --timings wraps every system in them, the profile's own too
#include "profile/_.c"
#include "types/_.c"
// Globals
byte zox_disable_process_skips = 0;

void module_dispose_zox(ecs *world, void* ctx) {
    dispose_component_ids();
}

void process_arguments_flecs(ecs *world, char* args[], int count) {
    (void) world;
    for (int i = 1; i < count; i++) {
        if (!strcmp(args[i], "--fps")) {
            target_fps = (byte) (atoi(args[i + 1]));
            i++;
            zox_logv("Target FPS [%i]", target_fps);
        } else if (!strcmp(args[i], "--singlethread")) {
            zox_disable_threads = 1;
            zox_logv("Threading Disabled");
        } else if (!strcmp(args[i], "-p") || !strcmp(args[i], "--profiler")) {
            profiler = 1;
            zox_logv("Profiler Enabled");
        }
    }
}

// Initializes our engine hooks
void initialize_zox(ecs* world) {
    zox_module_dispose(module_dispose_zox);
    clear_logs();
    initialize_component_ids();
}

// Core
#include "com/_.c"
#include "dat/color.c"
#include "dat/color_rgb.c"
#include "fun/_.c"
#include "time/_.c"
#include "sys/_.c"
#include "args/_.c"
#include "tst/_.c"

void import_core(ecs* world) {
    zox_module(core);
    initialize_zox(world);
    initialize_zox_profile(world);
    zox_components_core(world);
    zox_systems_core(world);
    initialize_tst(world);
    initialize_time_core(world);
    zox_add_module(args);
    initialize_tst_args(world);
#ifdef zox_tests
    zox_tsts_flecs(world);
#endif
}

