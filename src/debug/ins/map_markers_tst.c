#ifndef zox_module_universe
// tst: coop_map_markers, split screen: each player's minimap has a marker for the other (map_initialize_system)
//  - where a marker is placed is tst map_markers (maps, bare entities); this is that they're there in a coop game
//  - coop_map_markers_flight is the longer game tool: flying away (6000 blocks over 300 frames) without a crash
//  - run: bash bsh/tst.sh coop_map_markers (bash bsh/game_tests/run.sh coop_map_markers_flight for the flight)
int zox_tst_mm_stage = 0;
int zox_tst_mm_frames = 0;
entity zox_tst_mm_markers[2];

// under e (a canvas), the first with a tag (and linked to a player, if one), a few deep
static inline entity zox_tst_mm_find(ecs* world, entity e, entity tag, entity player, byte depth) {
    if (zox_has_id(e, tag) && (!player || zox_get_link(world, e, PlayerLink) == player)) {
        return e;
    }
    entity found = 0;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found && depth < 4; i++) {
            found = zox_tst_mm_find(world, it.entities[i], tag, player, depth + 1);
        }
    }
    return found;
}

byte zox_tst_coop_map_markers_ready(ecs* world) {
    if (!zox_tst_coop_playing(world)) {
        return 0;
    }
    if (zox_tst_mm_stage < 3) {
        zox_tst_waiting = "a marker for the other player on each minimap";
        for (int i = 0; i < 2; i++) {
            const entity canvas = zox_get_link(world, zox_players[i], CanvasLink);
            zox_tst_mm_markers[i] = zox_valid(canvas) ? zox_tst_mm_find(world, canvas, zox_id(MapMarker), zox_players[1 - i], 0) : 0;
        }
        return zox_valid(zox_tst_mm_markers[0]) && zox_valid(zox_tst_mm_markers[1]);
    }
    // flying away: its own minimap and stream move off the first's land (a crash, play test 2026-11-19)
    const entity a = zox_get_link(world, zox_players[0], CharacterLink);
    const entity b = zox_get_link(world, zox_players[1], CharacterLink);
    const float scale = zox_getv(zox_get_link(world, a, TerrainLink), BlockScale);
    const float3 p = zox_getv(a, Position3D);
    const float away = 20.0f * zox_tst_mm_frames;
    zox_setv(b, Position3D, ((float3) { p.x + away * scale, p.y, p.z + away * 0.5f * scale }));
    zox_setv(b, Velocity3D, float3_zero);
    zox_tst_progress(zox_tst_mm_frames);
    zox_tst_waiting = "the second player flying away";
    return ++zox_tst_mm_frames >= 300 ? ++zox_tst_mm_stage : 0;
}

void zox_tst_coop_map_markers_check(ecs* world) {
    for (int i = 0; i < 2; i++) {
        zox_tst_check(zox_valid(zox_tst_mm_markers[i]), "player [%i]'s minimap has no marker for player [%i]", i + 1, 2 - i);
    }
}

void zox_tst_coop_map_markers_flight_setup() {
    zox_tst_split_screen_huds_setup();
    zox_tst_mm_stage = 3;
}

void zox_tst_coop_map_markers_flight_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_mm_stage == 4, "the second player's flight stopped at stage [%i]", zox_tst_mm_stage);
}

#endif
