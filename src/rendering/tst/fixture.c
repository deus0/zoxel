// The renderer fixture: a module build boots no app (main.c's is the game's), its app tests boot this one
//  - apps' fixture (an sdl app and its gpu context, apps/sdl/tst/fixture.c), the renderer, a file manager loading the
//    shaders (ShadersReady); no game, camera or canvas (ui's fixture adds those, src/ui/tst/fixtures.c)
//  - a test's setup: zox_tst_set_setup(name, zox_tst_renderer_setup, 0), a full app boots its own
#if defined(zox_module_universe) && defined(zox_sdl)
entity zox_tst_renderer_boot(ecs* world, const char* name) {
    static entity app;
    if (app) {
        return app;
    }
    app = zox_tst_app_boot(world, name);
    if (!app) {
        return 0;
    }
    if (zox_init_glew() == EXIT_FAILURE || initialize_rendering(render_backend) == EXIT_FAILURE) {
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
static inline void zox_tst_renderer_setup(void) { }  // a full app boots its own
#endif

// an app test needing only a gpu context: in a module build the renderer fixture boots for it when it has no setup,
//  a setup of its own calls zox_tst_renderer_setup (nothing in a full app)
void zox_tst_renderer_set_app(const char* name) {
    zox_tst_set_app(name);
#ifdef zox_tst_renderer_fixture
    zox_tst_set_setup_default(name, zox_tst_renderer_setup);
#endif
}
