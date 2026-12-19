#if defined(zox_android) && defined(zox_tests)
#include <sys/system_properties.h>

void configure_android_test_arguments(int* argc, char*** argv) {
    static char android_tst[PROP_VALUE_MAX];
    static char android_vk_workers[PROP_VALUE_MAX];
    static char android_vk_direct[PROP_VALUE_MAX];
    static char android_vk_nocull[PROP_VALUE_MAX];
    static char android_cpu_meshing[PROP_VALUE_MAX];
    static char android_control[PROP_VALUE_MAX];   // a control pipe's fifo (debug/ins/control.c), i.e. in the app's files
    static char android_multiview[PROP_VALUE_MAX]; // 1: both eyes in one pass (--multiview), to try it on a headset
    static char android_mute[PROP_VALUE_MAX];      // 1: no sound (--mute), scripted headset runs (bsh/vr/quest.sh)
    static char android_autostart[PROP_VALUE_MAX]; // continue: --continue, new: --autostart (no menus, scripted runs)
    static char* android_argv[12];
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
    const byte tst = __system_property_get("debug.zoxel.tst", android_tst) > 0;
    const byte control = __system_property_get("debug.zoxel.control", android_control) > 0;
    const byte multiview = __system_property_get("debug.zoxel.multiview", android_multiview) > 0 && android_multiview[0] == '1';
    const byte mute = __system_property_get("debug.zoxel.mute", android_mute) > 0 && android_mute[0] == '1';
    const byte autostart = !tst && __system_property_get("debug.zoxel.autostart", android_autostart) > 0;
    if (!tst && !control && !multiview && !mute && !autostart) {
        return;
    }
    android_argv[0] = (*argv)[0];
    *argc = 1;
    if (tst) {
        android_argv[(*argc)++] = "--tst";
        android_argv[(*argc)++] = android_tst;
        android_argv[(*argc)++] = "--autostart";
        if (cpu_meshing) {
            android_argv[(*argc)++] = "--cpu_meshing";
        }
    }
    if (control) {
        android_argv[(*argc)++] = "--control";
        android_argv[(*argc)++] = android_control;
    }
    if (multiview) {
        android_argv[(*argc)++] = "--multiview";
    }
    if (mute) {
        android_argv[(*argc)++] = "--mute";
    }
    if (autostart && !strcmp(android_autostart, "continue")) {
        android_argv[(*argc)++] = "--continue";
    } else if (autostart && !strcmp(android_autostart, "new")) {
        android_argv[(*argc)++] = "--autostart";
    }
    android_argv[*argc] = NULL;
    *argv = android_argv;
}
#endif

void print_sdl() { }
