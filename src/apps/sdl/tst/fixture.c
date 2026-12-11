// The app fixture: a module build boots no app (main.c's is the game's), its sdl tests boot this one
//  - pathing, sdl and the engine's app: its window and gpu context; no renderer (rendering/tst/fixture.c adds it)
//  - a test's setup: zox_tst_set_setup(name, zox_tst_app_setup_or(NULL), 1), a full app boots its own
#ifdef zox_module_universe
entity zox_tst_app_boot(ecs* world, const char* name) {
    static entity app;
    if (app) {
        return app;
    }
    if (initialize_pathing(name) == EXIT_FAILURE || initialize_sdl(name) == EXIT_FAILURE) {
        zox_tst_check(0, "the app fixture couldn't initialize its platform");
        zox_tst_end("app fixture platform initialization failed");
        return 0;
    }
    app = spawn_engine_app(world, name);
    if (!app) {
        zox_tst_check(0, "the app fixture couldn't spawn its app");
        zox_tst_end("app fixture window failed");
    }
    return app;
}

void zox_tst_app_setup(void) {
    zox_tst_app_boot(zox_tst_world, "apps");
}
#define zox_tst_app_setup_or(fun) zox_tst_app_setup
#else
#define zox_tst_app_setup_or(fun) fun
#endif
