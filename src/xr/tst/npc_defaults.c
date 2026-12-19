// tst: xr_npc_defaults, a headset's lighter defaults (xr_lower_graphics_defaults) still fill the wild with npcs
//  - the npcs expected out in the wild round the player (npcs/fun/population.c): its spawn ring's columns, a chunk's
//    rolls (seed_range: min to max - 1), at the wild's population (population_base of 255)
//  - a headset's: at least half the desktop's, and a few (spawned a chunk out only it was one or two, the play test
//    saw none out of towns)
//  - run: bash bsh/tst.sh xr_npc_defaults
float zox_tst_xr_npcs_desktop = 0, zox_tst_xr_npcs_headset = 0;

static inline float zox_tst_xr_wild_npcs() {
    const float columns = (2 * character_spawn_distance + 1) * (2 * character_spawn_distance + 1);
    const float rolls = (character_spawn_rate_min + character_spawn_rate_max - 1) / 2.0f;
    return columns * rolls * population_base / 255.0f;
}

byte zox_tst_xr_npc_defaults_ready(ecs* world) {
    const byte depth = block_depth, rate = character_spawn_rate_max, distance = character_spawn_distance;
    const byte lod_near = terrain_lod_near, lod_far = terrain_lod_far, vertical = render_distance_y, grass = zox_grass_animation;
    const byte no_post = zox_disable_post_processing;
    zox_tst_xr_npcs_desktop = zox_tst_xr_wild_npcs();
    xr_lower_graphics_defaults(world);
    zox_tst_xr_npcs_headset = zox_tst_xr_wild_npcs();
    character_spawn_rate_max = rate;
    character_spawn_distance = distance;
    terrain_lod_near = lod_near;
    terrain_lod_far = lod_far;
    render_distance_y = vertical;
    zox_grass_animation = grass;
    zox_disable_post_processing = no_post;
    block_depth_set(world, depth);
    return 1;
}

void zox_tst_xr_npc_defaults_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] xr_npc_defaults wild npcs round the player: desktop [%.1f] headset [%.1f]",
        zox_tst_xr_npcs_desktop, zox_tst_xr_npcs_headset);
    zox_tst_check(zox_tst_xr_npcs_headset >= zox_tst_xr_npcs_desktop * 0.5f - 0.01f,
        "a headset's wild has [%.1f] npcs, under half the desktop's [%.1f]", zox_tst_xr_npcs_headset, zox_tst_xr_npcs_desktop);
    zox_tst_check(zox_tst_xr_npcs_headset >= 3, "a headset's wild has [%.1f] npcs round the player, too few to see",
        zox_tst_xr_npcs_headset);
}

void zox_tsts_xr_npc_defaults(ecs* world) {
    (void) world;
    zox_tst_add("xr_npc_defaults", zox_tst_xr_npc_defaults_ready, zox_tst_xr_npc_defaults_check, 10);
}
