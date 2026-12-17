#include "defines.c"
#include "includes.c"
#include "_/_.h"
#include "modules.h"

#include zox_nexus_game
int main(int argc, char* argv[]) {
#if defined(zox_android) && defined(zox_tests)
    configure_android_test_arguments(&argc, &argv);
#endif
    const byte launch_help = prepare_launch_arguments(argc, argv);
    zox_log("+ Starting Zox Engine +");
#ifdef zox_android
    __android_log_print(ANDROID_LOG_INFO, "SDL", "Zoxel Android logging TEST");
    zox_logv("Log Test 2");
#endif
    byte cores = get_cpu_count();    // gets our cpu core count
    set_cpu_tier2(cores);
    zox_logv("Initializing Flecs");
    ecs* world = zox_ecs(argc, argv);
    if (!world) {
        zox_loge("[zox_ecs] failed");
        return EXIT_FAILURE;
    }
    if (launch_help) {
        zox_add_module(zox);    // every module adds its launch help as it's imported
        run_launch_help(world, argv[0]);
        return EXIT_SUCCESS;
    }
    zox_logv("Initializing Zox Engine");
    zox_add_module(zox);
    zox_logv("Initializing Game");
    zox_add_module(zoxgame);
    zox_logv("Processing Terminal Commands");
    process_launch_arguments(world, argv, argc);
    zox_tst_setup_selected();
    zox_logv("Initialize Pathing");
    if (initialize_pathing(game_name) == EXIT_FAILURE) {
        zox_loge("Pathing Setup Failed.");
        return EXIT_FAILURE;
    }
    zox_logv("Initializing ECS Settings: FPS [%i]", target_fps);
    zox_ecs_settings(
        world,
        target_fps,
        cores); // sets ecs threads
    // TODO We should really hide the library used here
#ifdef zox_sdl
    if (initialize_sdl(game_name) == EXIT_FAILURE) {
        zox_loge("[initialize_sdl] failed");
        return EXIT_FAILURE;
    }
#endif
    zox_logv("Spawning Prefabs");
    zox_logv("Spawning Realm and Loading Assets");
    zox_logv("Spawning Game");
    entity game = spawn_game(world);
    zox_logv("Spawning App");
    entity app;
#ifdef zox_xr
    app = spawn_app(world, game_name);
    if (!xr_begin()) {
        zox_loge("[XR] xr_begin failed");
        return EXIT_FAILURE;
    }
#elif defined(zox_sdl)
    app = spawn_engine_app(world, game_name);
    if (app) {
        if (zox_init_glew() == EXIT_FAILURE) {
            return EXIT_FAILURE;
        }
        zox_logv("Setting App Icon [game.png]");
        spawn_window_icon(
            world,
            app,
            "game.bmp");
    }
#endif
#ifndef zox_headless
    zox_logv("Initializing Devices");
    spawn_devices_on_app(world, app);
    zox_logv("Initializing Rendering");
    initialize_rendering(render_backend);
#else
    app = spawn_headless_app(world);
#endif
    if (app) {
        zox_set_parent(world, game, app);
        zox_link(world, app, GameLink, game);
    }
    // Resource Loading
    spawn_file_manager(world, app);
    zox_logv("Running Main Loop [%s]", game_name);
    main_loop(world);
    zox_logv("Ended Main Loop [%s]", game_name);
    if (!save_journal_shutdown(world)) zox_exit_code = EXIT_FAILURE;
    zox_tst_main_ended();
#ifdef zox_xr
    SDL_Quit();
#endif
    dispose_zox(world);
    return zox_exit_code;
}
