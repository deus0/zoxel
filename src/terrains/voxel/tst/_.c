#include "arguments.c"
#include "vox_blocks.c"
#include "world_only.c"
#include "air_chunk.c"
#include "tilemap.c"
#include "place_mesh.c"
#include "water.c"
#include "water_flow.c"
#include "oil.c"
#include "water_splash.c"
#include "underwater.c"
static inline void zox_tst_room_set(ecs* world, entity chunk, byte3 position, byte value, byte data);
#include "light_helpers.c"
#include "place_top.c"
#include "dig_light.c"
#include "glow_relight.c"
#include "glow_views.c"
#include "sealed_dark.c"
#include "block_frames.c"

#include "streamers.c"

#include "frames.c"
#include "perf.c"
#include "lod_swap.c"
#include "perf_terrain.c"
#include "stream_unload.c"
#include "lighting_disabled.c"
#include "gpu_mesh.c"
#include "terrain_smoke.c"
#include "seams.c"
#include "seam_fixture.c"
#include "stream_seams.c"
#include "stream_seams_world.c"
#include "water_border.c"
#include "lod_floor_lights.c"
#include "lod_border_light.c"
#include "lod_swap_borders.c"
#include "chunk_mesh_flicker.c"
#include "lod_flyby.c"

void zox_tsts_terrain(ecs* world) {
    zox_tst_add("terrain_arguments", zox_tst_terrain_arguments_ready, zox_tst_terrain_arguments_check, 10);
    zox_tst_set_setup("terrain_arguments", NULL, 1);
    zox_tst_renderer_set_app("terrain_arguments");
    zox_tsts_tilemap(world);
    zox_tst_renderer_set_app("tilemap");
    zox_tst_add("place_mesh", zox_tst_place_mesh_ready, zox_tst_place_mesh_check, 120);
    zox_tst_set_setup("place_mesh", NULL, 1);
    zox_tst_add("place_mesh_top", zox_tst_place_mesh_top_ready, zox_tst_place_mesh_top_check, 120);
    zox_tst_set_setup("place_mesh_top", NULL, 1);
    zox_tst_add("water_block", zox_tst_water_block_ready, zox_tst_water_block_check, 120);
    zox_tst_set_setup("water_block", NULL, 1);
    zox_tst_add("water_flow", zox_tst_water_flow_ready, zox_tst_water_flow_check, 120);
    zox_tst_set_setup("water_flow", NULL, 1);
    zox_tst_add("oil_flow", zox_tst_oil_flow_ready, zox_tst_oil_flow_check, 120);
    zox_tst_set_setup("oil_flow", NULL, 1);
    zox_tst_add("water_splash", water_splash_ready, water_splash_check, 60);
    zox_tst_set_setup("water_splash", NULL, 1);
    zox_tst_add("underwater", zox_tst_underwater_ready, zox_tst_underwater_check, 30);
    zox_tst_set_setup("underwater", NULL, 1);
    zox_tst_add("dig_light", zox_tst_dig_light_ready, zox_tst_dig_light_check, 120);
    zox_tst_set_setup("dig_light", zox_tst_dig_light_setup, 1);
    zox_tst_add("glow_views", zox_tst_glow_views_ready, zox_tst_glow_views_check, 60);
    zox_tst_set_args("glow_views", "--window 128x128");
    zox_tst_set_setup("glow_views", zox_tst_gviews_setup, 1);
    zox_tst_add("lamp_views", zox_tst_lamp_views_ready, zox_tst_lamp_views_check, 60);
    zox_tst_set_args("lamp_views", "--window 128x128");
    zox_tst_set_setup("lamp_views", zox_tst_gviews_setup, 1);
    zox_tst_add("sealed_dark", zox_tst_sealed_dark_ready, zox_tst_sealed_dark_check, 60);
    zox_tst_set_setup("sealed_dark", NULL, 1);
    zox_tst_add("sealed_dark_top", zox_tst_sealed_dark_top_ready, zox_tst_sealed_dark_check, 60);
    zox_tst_set_setup("sealed_dark_top", NULL, 1);
    zox_tst_add("generated_dark", zox_tst_generated_dark_ready, zox_tst_generated_dark_check, 60);
    zox_tst_set_setup("generated_dark", NULL, 1);
    zox_tst_add("block_frames", zox_tst_block_frames_ready, zox_tst_block_frames_check, 90);
    zox_tst_set_setup("block_frames", NULL, 1);
    zox_tst_add("water_tile", zox_tst_water_tile_ready, zox_tst_water_tile_check, 60);
    zox_tsts_water_border(world);
    zox_tst_set_setup("water_tile", NULL, 1);
    zox_tsts_streamers(world);
    zox_tst_add("lod_floor_lights", zox_tst_lod_floor_lights_ready, zox_tst_lod_floor_lights_check, 60);
    zox_tst_set_setup("lod_floor_lights", zox_tst_lod_floor_lights_setup, 1);
    zox_tst_add("lod_border_light", zox_tst_lod_border_light_ready, zox_tst_lod_border_light_check, 60);
    zox_tst_set_setup("lod_border_light", zox_tst_lod_border_light_setup, 1);
    zox_tst_add("lod_swap_borders", zox_tst_lod_swap_borders_ready, zox_tst_lod_swap_borders_check, 90);
    zox_tst_set_setup("lod_swap_borders", zox_tst_lod_swap_borders_setup, 1);
    zox_tst_add("lod_refine_borders", zox_tst_lod_swap_borders_ready, zox_tst_lod_swap_borders_check, 90);
    zox_tst_set_setup("lod_refine_borders", zox_tst_lod_refine_borders_setup, 1);
    zox_tst_add("lod_refine_overlap", zox_tst_lod_swap_borders_ready, zox_tst_lod_swap_borders_check, 90);
    zox_tst_set_setup("lod_refine_overlap", zox_tst_lod_refine_overlap_setup, 1);
    zox_tst_add("lod_light_flash", zox_tst_lod_swap_borders_ready, zox_tst_lod_swap_borders_check, 90);
    zox_tst_set_setup("lod_light_flash", zox_tst_lod_light_flash_setup, 1);
    zox_tsts_lod_swap(world);
    zox_tsts_perf(world);
    zox_tsts_terrain_gpu_mesh(world);
    zox_tst_add("terrain_smoke", zox_tst_terrain_smoke_ready, zox_tst_terrain_smoke_check, 60);
    zox_tst_set_args("terrain_smoke", "--window 64x64");
    zox_tst_set_setup("terrain_smoke", zox_tst_terrain_smoke_setup, 1);
    zox_tst_add("liquid_smoke", zox_tst_terrain_smoke_ready, zox_tst_terrain_smoke_check, 60);
    zox_tst_set_args("liquid_smoke", "--window 64x64");
    zox_tst_set_setup("liquid_smoke", zox_tst_liquid_smoke_setup, 1);
    zox_tst_add("liquids_smoke", zox_tst_terrain_smoke_ready, zox_tst_terrain_smoke_check, 60);
    zox_tst_set_args("liquids_smoke", "--window 128x128");   // its liquids a small part of the view
    zox_tst_set_setup("liquids_smoke", zox_tst_liquids_smoke_setup, 1);
    zox_tsts_perf_terrain(world);
    zox_tsts_stream_unload(world);
    zox_tst_add("lighting_disabled", zox_tst_lighting_disabled_ready, zox_tst_lighting_disabled_check, 60);
    zox_tst_set_setup("lighting_disabled", zox_tst_disabled_setup, 1);
    zox_tsts_stream_seams(world);
    zox_tsts_stream_seams_world(world);
    zox_tsts_chunk_mesh_flicker(world);
    zox_tsts_lod_flyby(world);
    // a gpu context alone: the renderer fixture in terrains' own build
    static const char* app_tests[] = {
        "place_mesh", "place_mesh_top", "water_block", "water_flow", "oil_flow", "water_splash", "dig_light",
        "sealed_dark", "sealed_dark_top", "generated_dark", "block_frames", "water_tile", "no_lods", "render_distance",
        "terrain_delete", "chunk_mesh_faces", "liquid_smoke", "liquids_smoke", "terrain_gpu_mesh",
        "terrain_meshing_depth5", "terrain_meshing_view", "terrain_smoke",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_renderer_set_app(app_tests[i]);
    }
    // the full app's: streamed land is generated by heights (above terrains); glow_views and lamp_views look through
    //  the menu camera's post pass (the ui fixture's screen camera drew no chunks), lamp_views' lamp model is vodes'
    static const char* full_tests[] = {
        "two_streamers", "coop_streamers", "region_lods", "region_stream", "region_unload", "stream_unload", "lod_flyby", "lighting_disabled", "tables_stream",
        "perf_terrain", "glow_views", "lamp_views",
    };
    for (uint i = 0; i < sizeof(full_tests) / sizeof(*full_tests); i++) {
        zox_tst_set_full(full_tests[i]);
    }
}
