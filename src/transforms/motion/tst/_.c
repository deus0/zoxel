#include "follow_offset.c"
#include "trail_stack.c"

static void zox_tsts_motion(void) {
    zox_tst_add("follow_offset", zox_tst_follow_offset_ready, zox_tst_follow_offset_check, 30);
    zox_tst_set_setup("follow_offset", NULL, 1);
    zox_tst_add("trail_stack", zox_tst_follow_offset_ready, zox_tst_trail_stack_check, 30);
    zox_tst_set_manual("trail_stack");
    zox_tst_set_setup("trail_stack", NULL, 1);
}
