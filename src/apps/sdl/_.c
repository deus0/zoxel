
uint channel_sample_rate = 44100;
#include "wrp/phosh.c"
#include "wrp/webasm.c"
#include "wrp/_.c"
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "inputs/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "tst/_.c"

void initialize_sounds() {
    if (nosounds) {
        return;
    }
    // without it the game plays silent, initialize_sdl_audio logs why (no device is a warning, not an error)
    if (initialize_sdl_audio(channel_sample_rate) == EXIT_SUCCESS) {
        audio_enabled = 1;
    }
}

static void process_launch_sdl(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "sdl"), argv)) {
            process_terminal_sdl(world, argv, 3);
        }
    }
}

void import_sdl(ecs* world) {
    zox_module(sdl);
    zox_components_sdl(world);
    zox_systems_sdl(world);
    zox_module_dispose(dispose_apps_sdl);
    static const char* launch_args[] = { "--opengles", "--es", "--openglcore", "--verbose" };
    spawn_launch_args(world, zox_lookup(world, "sdl"), launch_args, 4);
    zox_on_add(process_launch_sdl, [none] args.ArgInvoke);
    spawn_prefabs_sdl(world);
    initialize_sounds();
    zox_add_module(sdl_inputs);
#ifdef zox_tests
    zox_tsts_sdl();
#endif
    // Setting idk
    // SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
    if (is_on_phosh()) {
        zox_log("Phosh Detected. Disabling Decor.");
        disable_apps_decor = 1;
        fullscreen = 1;
    }
}