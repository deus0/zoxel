#include "follow_offset.c"

static void zox_tsts_motion(void) {
    zox_tst_add("follow_offset", zox_tst_follow_offset_ready, zox_tst_follow_offset_check, 30);
    zox_tst_set_setup("follow_offset", NULL, 1);
}
