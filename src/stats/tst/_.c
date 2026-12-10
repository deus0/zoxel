#include "id_window.c"
#include "statbars_hide.c"
#include "window_toggle.c"
#include "regen.c"
#include "player_respawn.c"
#include "icon_overlays.c"

void zox_tsts_stats(ecs* world) {
#ifndef zox_module_universe
    zox_tsts_id_window(world);
    zox_tsts_statbars_hide(world);
    zox_tsts_stat_icon_overlays();
    zox_tsts_window_toggle(world);
#endif
    zox_tst_add("sleep_regen", zox_tst_sleep_regen_ready, zox_tst_sleep_regen_check, 30);
    zox_tst_set_setup("sleep_regen", zox_tst_world_setup, 1);
#ifndef zox_module_universe
    zox_tsts_player_respawn(world);
#endif
}
