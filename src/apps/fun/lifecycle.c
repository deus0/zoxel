// GPU dispose/restore follows app focus and window lifecycle; Imports observes these events.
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
        zox_add(main_app, GpuDispose);
        zox_remove(main_app, GpuDispose);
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
        zox_add(main_app, GpuRestore);
        zox_remove(main_app, GpuRestore);
#ifdef zox_tests
        zox_gpu_restores++;
#endif
        rendering = 1;
        minimized = 0;
        updating_time = 1;
        skip_time_to_current();
    }
}
