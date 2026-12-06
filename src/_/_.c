/*
 * +----------------------------------------------------------+
 * | Zox Module: _                   -The Lowest of the Lows- |
 * |                                                          |
 * |  Flecs - Maths - Data Types - Strings                    |
 * |                                                          |
 * +----------------------------------------------------------+
 *
 *  Notes
 *
 *      - the lowest module: plain c (logs, maths, collections, flecs wrappers), then core.c, the first flecs module
 *        (components, systems, timing, settings, events, tests)
 *
 *  TODO
 *
 *      - Remove the number of sub folders
 *      - Compile Modules seperately
 *
 */
#ifdef zox_debug
    #ifndef zox_safety_checks
        #define zox_safety_checks
    #endif
#endif

#include "logs/_.c"
#include "dat/_.c"
#include "dat/color_rgb.c"
#include "memory/_.c"
#include "../base/collections/macros/_.c"
#include "maths/_.c"
#include "flecs/_.c"
#include "platforms/defines.c"
#include "platforms/_.c"
#include "args/terminal_command.c"
#include "strings/_.c"
#include "types/_.c"
#include "sta/_.c"
#include "windows/_.c"

// Globals
byte zox_disable_process_skips = 0;

// Hooks
zox_hook(files_load, (ecs* world), (world))
zox_hook(spawn_prefabs, (ecs* world), (world))
zox_hook(on_boot, (ecs* world, entity app), (world, app))

void module_dispose_zox(ecs *world, void* ctx) {
    dispose_hook_terminal_command();
    dispose_game_store();
    dispose_hook_files_load();
    dispose_hook_on_boot();
    dispose_hook_spawn_prefabs();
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
    initialize_hook_terminal_command();
    initialize_hook_files_load();
    initialize_hook_spawn_prefabs();
    initialize_hook_on_boot();
    initialize_component_ids();
    add_hook_terminal_command(process_arguments_flecs);
    add_hook_on_boot(on_boot_game_store);
/*#if zox_web
    add_to_update_loop(update_web_canvas);
#endif*/
}

// core: the first flecs module, on top of the plain c above (it was src/core)
#include "core.c"
