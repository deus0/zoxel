#if defined(zox_android) && defined(zox_tests)
#include <sys/system_properties.h>

void configure_android_test_arguments(int* argc, char*** argv) {
    static char android_tst[PROP_VALUE_MAX];
    static char android_vk_workers[PROP_VALUE_MAX];
    static char android_vk_direct[PROP_VALUE_MAX];
    static char android_vk_nocull[PROP_VALUE_MAX];
    static char android_cpu_meshing[PROP_VALUE_MAX];
    static char* android_argv[8];
    if (__system_property_get("debug.zoxel.vk_workers", android_vk_workers) > 0) {
        setenv("ZOX_VK_WORKERS", android_vk_workers, 1);
    }
    if (__system_property_get("debug.zoxel.vk_direct", android_vk_direct) > 0) {
        setenv("ZOX_VK_DIRECT", android_vk_direct, 1);
    }
    if (__system_property_get("debug.zoxel.vk_nocull", android_vk_nocull) > 0) {
        setenv("ZOX_VK_NOCULL", android_vk_nocull, 1);
    }
    const byte cpu_meshing = __system_property_get("debug.zoxel.cpu_meshing", android_cpu_meshing) > 0;
    if (__system_property_get("debug.zoxel.tst", android_tst) > 0) {
        android_argv[0] = (*argv)[0];
        android_argv[1] = "--tst";
        android_argv[2] = android_tst;
        android_argv[3] = "--autostart";
        *argc = 4;
        if (cpu_meshing) {
            android_argv[(*argc)++] = "--cpu_meshing";
        }
        android_argv[*argc] = NULL;
        *argv = android_argv;
    }
}
#endif

void print_sdl() { }
