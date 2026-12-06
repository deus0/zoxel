// GPU dispose/restore follows app focus and window lifecycle; rendering modules register their resource walks here.
zox_hook(gpu_dispose, (ecs* world), (world))
zox_hook(gpu_restore, (ecs* world), (world))

byte did_dispose_resources = 0;
#ifdef zox_tests
uint zox_gpu_disposals = 0;
uint zox_gpu_restores = 0;
#endif

void opengl_dispose_resources(ecs *world) {
    if (!did_dispose_resources) {
        did_dispose_resources = 1;
        rendering = 0;
        minimized = 1;
        updating_time = 0;
        run_hook_gpu_dispose(world);
#ifdef zox_tests
        zox_gpu_disposals++;
#endif
#if defined(zox_vulkan) && defined(zox_android)
        zox_sdl_vulkan_lost();
#endif
    }
}

void opengl_restore_resources(ecs *world) {
    if (did_dispose_resources) {
        did_dispose_resources = 0;
#if defined(zox_vulkan) && defined(zox_android)
        zox_sdl_vulkan_found(zox_valid(main_app) && zox_has(main_app, SDLWindow) ? zox_getv(main_app, SDLWindow) : NULL);
#endif
        run_hook_gpu_restore(world);
#ifdef zox_tests
        zox_gpu_restores++;
#endif
        rendering = 1;
        minimized = 0;
        updating_time = 1;
        skip_time_to_current();
    }
}
