// tst: map_npc_markers, npcs near a map's player get a marker on it by kind, moved with them, gone as they go
//  (map_npc_marker_system, map_marker_system)
//  - bare: a map as tst map_markers (a view 128 pixels across, 2 pixels a block, half a block a unit: 16 units either
//      way), npcs (Npc) round its player: a villager, a monster, a critter, another villager and a monster off it
//  - looks: each its kind's style (MapMarkerVillager, Monster, Critter: colours from the theme), a monster an x
//    (texture_graph_plus); a quest giver's ! is tst map_quest_marker
//  - then: the villager moves 4 blocks east (its marker 8 pixels right or left as flipped), the critter is deleted
//      (its marker with it, the unlink callback), the monster walks off the map (its marker deleted)
#define zox_tst_nm_count 5
static entity zox_tst_nm_npcs[zox_tst_nm_count];
static entity zox_tst_nm_markers[zox_tst_nm_count];
static int zox_tst_nm_frames = 0;
static const float3 zox_tst_nm_offsets[zox_tst_nm_count] = { { 1, 0, 0 }, { -3, 0, 2 }, { 0, 0, -4 }, { 5, 0, 5 },
    { 40, 0, 0 } };

static void zox_tst_nm_spawn(ecs* world) {
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, zox_tst_mk_scale);
    const entity map = zox_new();
    zox_set_link(world, map, PlayerLink, zox_tst_mk_player(world, zox_tst_mk_origin));
    zox_set_link(world, map, TerrainLink, terrain);
    const entity body = zox_new();
    zox_setv(body, Layer, 1);
    zox_set_parent(world, body, map);
    const entity view = zox_new();
    zox_add(view, MapView);
    zox_setv(view, LayoutSize, int2_single(128));
    zox_setv(view, TextureSize, int2_single(32));
    zox_setv(view, MapBlocksPerTexel, 2);
    zox_set_parent(world, view, body);
    for (int i = 0; i < zox_tst_nm_count; i++) {
        const entity e = zox_tst_nm_npcs[i] = zox_new();
        zox_add(e, Npc);
        zox_setv(e, Position3D, float3_add(zox_tst_mk_origin, zox_tst_nm_offsets[i]));
    }
    zox_add(zox_tst_nm_npcs[0], Villager);
    zox_add(zox_tst_nm_npcs[1], Monster);
    zox_add(zox_tst_nm_npcs[2], Critter);
    zox_add(zox_tst_nm_npcs[3], Villager);
    zox_add(zox_tst_nm_npcs[4], Monster);
}

// each npc's markers: one each on the map, none off it
static void zox_tst_nm_looks(ecs* world) {
    // each its kind's style's fill (the theme's, or the engine's neutral)
    const color fills[] = { style_fill(world, zox_id(MapMarkerVillager)), style_fill(world, zox_id(MapMarkerMonster)),
        style_fill(world, zox_id(MapMarkerCritter)), style_fill(world, zox_id(MapMarkerVillager)) };
    for (int i = 0; i < zox_tst_nm_count; i++) {
        const int count = zox_get_links_count(world, zox_tst_nm_npcs[i], MapMarkerLinks);
        zox_tst_check(count == (i < 4), "npc [%i] has [%i] markers", i, count);
        const entity marker = zox_tst_nm_markers[i] = zox_get_link_index(world, zox_tst_nm_npcs[i], MapMarkerLinks, 0);
        if (i >= 4 || !zox_valid(marker)) {
            continue;
        }
        zox_tst_check(color_equal(zox_getv(marker, FillColor), fills[i]), "npc [%i]'s marker is the wrong colour", i);
        zox_tst_check(zox_valid(zox_get_link(world, marker, ElementStyleLink)), "marker [%i] doesn't follow a style", i);
        zox_tst_check(zox_get_link(world, marker, CharacterLink) == zox_tst_nm_npcs[i], "marker [%i] isn't its npc's", i);
        zox_tst_check((zox_get_link(world, marker, NodeGraphLink) == texture_graph_plus) == (i == 1), "marker [%i] is the wrong shape", i);
    }
}

static byte zox_tst_map_npc_markers_ready(ecs* world) {
    zox_tst_nm_frames++;
    if (zox_tst_nm_frames == 1) {
        zox_tst_nm_spawn(world);
    } else if (zox_tst_nm_frames == 6) {
        zox_tst_nm_looks(world);
        zox_setv(zox_tst_nm_npcs[0], Position3D, float3_add(zox_tst_mk_origin, (float3) { 2, 0, 0 }));
        zox_delete(zox_tst_nm_npcs[2]);
        zox_setv(zox_tst_nm_npcs[1], Position3D, float3_add(zox_tst_mk_origin, (float3) { 0, 0, 30 }));
    }
    return zox_tst_nm_frames >= 12;
}

static void zox_tst_map_npc_markers_check(ecs* world) {
    const int2 at = zox_valid(zox_tst_nm_markers[0]) ? zox_getv(zox_tst_nm_markers[0], LayoutPosition) : int2_zero;
    const int east = zox_maps_flip_x ? -8 : 8;
    zox_tst_check(abs(at.x - east) <= 1 && abs(at.y) <= 1, "the villager's marker is at [%i %i], not [%i 0]", at.x, at.y,
        east);
    zox_tst_check(!zox_valid(zox_tst_nm_markers[2]), "the deleted critter's marker is still there");
    zox_tst_check(!zox_valid(zox_tst_nm_markers[1]), "the monster off the map still has its marker");
    zox_tst_check(zox_valid(zox_tst_nm_markers[3]), "the villager standing still lost its marker");
}

void zox_tsts_map_npc_markers(ecs* world) {
    zox_tst_add("map_npc_markers", zox_tst_map_npc_markers_ready, zox_tst_map_npc_markers_check, 10);
    zox_tst_set_setup("map_npc_markers", NULL, 1);
}
