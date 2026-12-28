// speed runs of the whole game (bash bsh/tests/perf.sh) and a picture tool
#include "perf_place.c"
#include "move_views.c"
#include "portal_room.c"
#include "perf_portals.c"
#include "perf_pals.c"

void zox_tsts_zoxel_actions(ecs* world) {
    zox_tsts_move_views(world);
    zox_tsts_perf_place(world);
    zox_tst_add("perf_pals", zox_tst_perf_pals_ready, zox_tst_perf_pals_check, 180);
    zox_tst_set_setup("perf_pals", zox_tst_level_setup, 0);
    zox_tst_set_args("perf_pals", "--novsync");
    zox_tst_set_perf("perf_pals");
    zox_tst_add("perf_portals", zox_tst_perf_portals_ready, zox_tst_perf_portals_check, 400);
    zox_tst_set_setup("perf_portals", zox_tst_level_setup, 0);
    zox_tst_set_args("perf_portals", "--novsync");
    zox_tst_set_perf("perf_portals");
}
