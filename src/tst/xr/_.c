// the speed run of portals in a headset's frame
#include "perf_portals.c"

void zox_tsts_zoxel_xr(ecs* world) {
    (void) world;
    zox_tst_add("xr_perf_portals", zox_tst_xr_perf_portals_ready, zox_tst_xr_perf_portals_check, 400);
    zox_tst_set_setup("xr_perf_portals", zox_tst_xr_sim_setup, 1);
    zox_tst_set_args("xr_perf_portals", "--novsync --window 1440x720");
    zox_tst_set_perf("xr_perf_portals");
}
