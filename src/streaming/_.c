/*
 * +------------------------------------------------------------------+
 * | Zox Module: Streaming                                            |
 * |                                                                  |
 * |  Position Change Detection - Spawn Queue                         |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_streaming(ecs* world) {
    zox_module(streaming);
    zox_components_streaming(world);
    zox_systems_streaming(world);
    // initialize_settings_streaming(world);
    zox_define_prefabs_streaming(world);
#ifdef zox_tests
    zox_tsts_streaming();
    zox_tsts_camera_frustum();
    zox_tsts_cull_frame(world);
    zox_tsts_stream_end(world);
    zox_tsts_streamer_margin(world);
#endif
}
