// speed runs of the whole game and pictures of its terrain
#include "perf.c"
#include "perf_stream_game.c"
#include "perf_idle.c"
#include "perf_rotate.c"
#include "terrain_playtest.c"
#include "occlusion_count.c"

void zox_tsts_zoxel_terrains(ecs* world) {
    zox_tst_add("perf_stream", zox_tst_perf_stream_ready, zox_tst_perf_stream_check, 180);
    zox_tst_set_game("perf_stream");    // the longer game-flow profiling tool, run explicitly
    zox_tst_set_perf("perf_stream");
    zox_tst_add("perf_stream_edge", zox_tst_perf_stream_ready, zox_tst_perf_stream_check, 180);
    zox_tst_set_setup("perf_stream_edge", zox_tst_perf_edge_setup, 0);    // the byte on: steps walk back over the same edge
    zox_tst_set_game("perf_stream_edge");    // the body walked back and forth over a chunk edge, run explicitly
    zox_tst_set_perf("perf_stream_edge");
    zox_tst_add("perf_fly", zox_tst_perf_fly_ready, zox_tst_perf_fly_check, 120);
    zox_tst_set_game("perf_fly");       // continuous game-flow profiling, like perf_stream
    zox_tst_set_perf("perf_fly");
    zox_tst_add("perf_stream_game", zox_tst_perf_stream_game_ready, zox_tst_perf_stream_game_check, 300);
    zox_tst_set_game("perf_stream_game");   // the whole game walked then flown, a fixed path
    zox_tst_set_perf("perf_stream_game");
    zox_tst_add("terrain_playtest", zox_tst_terrain_playtest_ready, zox_tst_terrain_playtest_check, 90);
    zox_tst_set_game("terrain_playtest");
    zox_tst_set_tool("terrain_playtest");
    zox_tst_add("occlusion_count", zox_tst_occlusion_count_ready, zox_tst_occlusion_count_check, 300);
    zox_tst_set_game("occlusion_count");
    zox_tst_set_tool("occlusion_count");    // counts what occlusion could hide: doc/plans/occlusion_culling.md step 0
    zox_tst_add("perf_idle", zox_tst_perf_idle_ready, zox_tst_perf_idle_check, 600);
    zox_tst_set_setup("perf_idle", zox_tst_level_setup, 0);
    zox_tst_set_app("perf_idle");
    zox_tst_set_perf("perf_idle");
    zox_tst_add("perf_rotate", zox_tst_perf_rotate_ready, zox_tst_perf_rotate_check, 600);
    zox_tst_set_setup("perf_rotate", zox_tst_level_setup, 0);
    zox_tst_set_app("perf_rotate");
    zox_tst_set_perf("perf_rotate");
}
