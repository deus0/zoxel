/*
 * +--------------------------------------------------------------+
 * | Zox Module: Signs                                            |
 * |                                                              |
 * |  Words On A Board - On A Stick - Hung On A Side              |
 * |                                                              |
 * |  Uses: Block Datas - Vodes - Items - 3D Texts - Windows      |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - doc/features/signs.md
 */
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_signs(ecs* world) {
    zox_module(signs);
    zox_components_signs(world);
    zox_systems_signs(world);
    zox_events_signs(world);
#if defined(zox_tests) && !defined(zox_module_universe)
    zox_tsts_signs(world);
#endif
}
