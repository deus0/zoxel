
// zoxel apps: handles os windows, using (sdl, glut) libraries

#if defined(zox_vulkan) && defined(zox_android)
void zox_sdl_vulkan_lost(void);
void zox_sdl_vulkan_found(SDL_Window* window);
#endif
#include "com/_.c"
#include "windows/_.c"
#include "set/_.c"
#ifdef zox_headless
    #include "headless/_.c"
#endif
#include "pre/_.c"
#include "fun/lifecycle.c"
#ifdef zox_sdl
    #include "sdl/_.c"
#elif zox_glut
    #include "glut/_.c"
#elif zox_glfw
    #include "glfw/_.c"
#endif
#include "fun/_.c"
#include "eve/_.c"
#include "sys/_.c"

void module_dispose_apps(ecs* world, void* ctx) {
    (void) world;
    (void) ctx;
}

static void process_launch_apps(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "apps"), argv)) {
            process_arguments_apps(world, argv, 3);
        }
    }
}

void import_apps(ecs* world) {
    zox_module(apps);
    zox_module_dispose(module_dispose_apps);
    zox_components_apps(world);
    zox_systems_apps(world);
    static const char* launch_args[] = { "-z", "--headless", "-w", "--windowed", "-f", "--fullscreen", "-g", "--halfscreen",
        "-s", "--splitscreen", "--vsync", "--enablevsync", "--disablevsync", "--novsync", "--background", "--sounds",
        "--nodecor", "--1080p", "--nohud", "--noui", "--noskybox", "--gles" };
    spawn_launch_args(world, zox_lookup(world, "apps"), launch_args, 22);
    zox_on_add(process_launch_apps, [none] args.ArgInvoke);
    zox_prefabs_apps(world);
    zox_apps_events(world);
#ifdef zox_sdl
    zox_add_module(sdl);
#elif zox_glut
    zox_add_module(glut);
#endif
}
