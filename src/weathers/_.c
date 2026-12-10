/*
 * +----------------------------------------------------------+
 * | Zox Module: Weathers                                     |
 * |                                                          |
 * |  Skybox - Clouds - Rain - Wind - Fog                     |
 * |                                                          |
 * +----------------------------------------------------------+
 */
byte override_sky = 0;
color_rgb override_sky_fill = color_rgb_red;
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "eve/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void gpu_restore_weathers_event(iter* it) {
    zox_sys_world();
    gpu_restore_weathers(world);
}

void import_weathers(ecs* world) {
    zox_on_add(gpu_restore_weathers_event, [none] rendering.RenderingRestored);
    zox_module(weathers);
    zox_components_weather(world);
    zox_systems_weather(world);
    zox_prefabs_weather(world);
    zox_shaders_weather(world);
    zox_events_weather(world);
#ifdef zox_tests
    zox_tsts_weathers();
#endif
}
