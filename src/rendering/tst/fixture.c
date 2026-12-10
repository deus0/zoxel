// The renderer fixture: a module build boots no app (main.c's is the game's), its app tests boot this one
//  - an sdl app, its gpu context and the renderer, a file manager loading the shaders (ShadersReady); no game,
//    camera or canvas (ui's fixture adds those, src/ui/tst/fixtures.c)
//  - a test's setup: zox_tst_set_setup(name, zox_tst_renderer_setup, 0), a full app boots its own
#if defined(zox_module_universe) && defined(zox_sdl)
entity zox_tst_renderer_boot(ecs* world, const char* name) {
    static entity app;
    if (app) {
        return app;
    }
    if (initialize_pathing(name) == EXIT_FAILURE || initialize_sdl(name) == EXIT_FAILURE) {
        zox_tst_check(0, "the renderer fixture couldn't initialize its platform");
        zox_tst_end("renderer fixture platform initialization failed");
        return 0;
    }
    app = spawn_engine_app(world, name);
    if (!app || zox_init_glew() == EXIT_FAILURE || initialize_rendering(render_backend) == EXIT_FAILURE) {
        zox_tst_check(0, "the renderer fixture couldn't initialize rendering");
        zox_tst_end("renderer fixture rendering initialization failed");
        return 0;
    }
    spawn_file_manager(world, app);
    return app;
}

void zox_tst_renderer_setup(void) {
    zox_tst_renderer_boot(zox_tst_world, "rendering");
}
#define zox_tst_renderer_setup_or(fun) zox_tst_renderer_setup
#define zox_tst_renderer_fixture    // a setup of a test's own boots it too: #ifdef zox_tst_renderer_fixture
#else
#define zox_tst_renderer_setup_or(fun) fun
#endif
