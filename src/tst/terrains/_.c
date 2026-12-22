// game tests of terrains: they play the game (the player, controllers/tst)
#include "glow_relight.c"
#include "perf.c"
#include "perf_stream_game.c"
#include "lod_chunk_lights.c"
#include "lod_swap.c"
#include "perf_idle.c"
#include "perf_rotate.c"
#include "terrain_faces.c"
#include "terrain_playtest.c"
#include "play_still.c"
#include "occlusion_count.c"

void zox_tsts_zoxel_terrains(ecs* world) {
    zox_tst_add("glow_relight", zox_tst_glow_relight_ready, zox_tst_glow_relight_check, 120);
    zox_tst_set_setup("glow_relight", NULL, 1);    // an air chunk of its own, no level
    zox_tst_add("lod_chunk_lights", zox_tst_lod_chunk_lights_ready, zox_tst_lod_chunk_lights_check, 120);
    // a random world's: its homes' dark rooms in a coarse lod failed it now and then. A game test, a tool to look at a
    //  world with; its checks are tst lod_floor_lights' (set by hand) and lod_lights' (the stale read)
    zox_tst_set_game("lod_chunk_lights");
    zox_tst_add("lod_swap", zox_tst_lod_swap_ready, zox_tst_lod_swap_check, 120);
    // game flow: its checks by hand are tst lod_swap_borders' (a chunk3 parent's lods swapped, holes every frame)
    zox_tst_set_game("lod_swap");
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
    zox_tst_add("terrain_faces", zox_tst_terrain_faces_ready, zox_tst_terrain_faces_check, 120);
    zox_tst_set_game("terrain_faces");
    zox_tst_add("terrain_playtest", zox_tst_terrain_playtest_ready, zox_tst_terrain_playtest_check, 90);
    zox_tst_set_game("terrain_playtest");
    zox_tst_set_tool("terrain_playtest");
    zox_tst_add("play_still", zox_tst_play_still_ready, zox_tst_play_still_check, 240);
    zox_tst_set_game("play_still");     // the whole game standing still: no chunk beside the camera may stop drawing
    zox_tst_add("occlusion_count", zox_tst_occlusion_count_ready, zox_tst_occlusion_count_check, 300);
    zox_tst_set_game("occlusion_count");
    zox_tst_set_tool("occlusion_count");    // counts what occlusion could hide: doc/plans/occlusion_culling.md step 0
    zox_tst_add("perf_idle", zox_tst_perf_idle_ready, zox_tst_perf_idle_check, 600);
    zox_tst_set_setup("perf_idle", zox_tst_level_setup, 0);
    zox_tst_set_app("glow_relight");
    zox_tst_set_app("perf_idle");
    zox_tst_set_perf("perf_idle");
    zox_tst_add("perf_rotate", zox_tst_perf_rotate_ready, zox_tst_perf_rotate_check, 600);
    zox_tst_set_setup("perf_rotate", zox_tst_level_setup, 0);
    zox_tst_set_app("perf_rotate");
    zox_tst_set_perf("perf_rotate");
}
