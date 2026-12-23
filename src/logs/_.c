/*
 * +------------------------------------------------------+
 * | Zox Module: Logs                                     |
 * |                                                      |
 * |  A player's game log - its window - lines on screen  |
 * |                                                      |
 * |  Uses: Huds - Ui - Sky (the time of day)             |
 * |                                                      |
 * +------------------------------------------------------+
 */
// doc/modules/logs.md; the debug prints (zox_log) are src/_/fun/logs.c, not this
#define game_log_max 100            // lines a log keeps, the oldest dropped
#define game_log_text_max 96        // characters a line's text is written in
#include "com/_.c"
#include "fun/_.c"
#include "eve/_.c"
#include "ui/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_logs(ecs* world) {
    zox_module(logs);
    zox_components_game_log(world);
    zox_events_game_log(world);
    zox_add_module(logs_ui);
#ifdef zox_tests
    zox_tsts_game_log(world);
#endif
}
