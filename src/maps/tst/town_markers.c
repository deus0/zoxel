// tst: map_town_markers, the 3 towns closest to a map's player marked on it (map_town_marker_system)
//  - bare: a map as tst map_markers (128 pixels across, 2 pixels a block), towns 900, 500, 10 and 50 blocks east of its
//      player: 3 markers, the furthest town without one, those off the map on its right edge, the closest one solid
//  - a dungeon among them: its own marker, a skull, the towns' as they were
//  - then the closest town goes: its marker is another's, the furthest shown
#define zox_tst_tm_count 4
static const int zox_tst_tm_blocks[zox_tst_tm_count] = { 900, 500, 10, 50 };
static entity zox_tst_tm_towns[zox_tst_tm_count];
static entity zox_tst_tm_body;
static entity zox_tst_tm_dungeon;
static int zox_tst_tm_frames = 0;

static entity zox_tst_tm_marker(ecs* world, entity town) {
    entity markers[8];
    const int count = zox_get_children_by_id(world, zox_tst_tm_body, markers, 8, zox_id(MapTownMarker));
    zox_tst_check(count == 3, "[%i] towns are marked, not 3", count);
    for (int i = 0; i < count; i++) {
        if (zox_get_link(world, markers[i], MapPlaceLink) == town) {
            return markers[i];
        }
    }
    return 0;
}

static byte zox_tst_map_town_markers_ready(ecs* world) {
    if (++zox_tst_tm_frames == 1) {
        zox_tst_tm_body = zox_tst_mk_map(world);
        for (int i = 0; i < zox_tst_tm_count; i++) {
            zox_tst_tm_towns[i] = zox_new();
            zox_add(zox_tst_tm_towns[i], Town);
            zox_setv(zox_tst_tm_towns[i], BlockPosition2, ((int2) {
                (int) (zox_tst_mk_origin.x / zox_tst_mk_scale) + zox_tst_tm_blocks[i],
                (int) (zox_tst_mk_origin.z / zox_tst_mk_scale) }));
        }
        zox_tst_tm_dungeon = zox_new();
        zox_add(zox_tst_tm_dungeon, Dungeon);
        zox_setv(zox_tst_tm_dungeon, BlockPosition2, ((int2) { (int) (zox_tst_mk_origin.x / zox_tst_mk_scale) + 20,
            (int) (zox_tst_mk_origin.z / zox_tst_mk_scale) }));
    } else if (zox_tst_tm_frames == 6) {
        const int side = zox_maps_flip_x ? -1 : 1;
        zox_tst_check(!zox_tst_tm_marker(world, zox_tst_tm_towns[0]), "the furthest town is marked");
        for (int i = 1; i < zox_tst_tm_count; i++) {
            const entity marker = zox_tst_tm_marker(world, zox_tst_tm_towns[i]);
            zox_tst_check(zox_valid(marker), "the town [%i] blocks away isn't marked", zox_tst_tm_blocks[i]);
            if (!zox_valid(marker)) {
                continue;
            }
            const int2 at = zox_getv(marker, LayoutPosition);
            const int edge = 64 - zox_getv(marker, LayoutSize).x / 2;
            const int x = int_min(edge, zox_tst_tm_blocks[i] * 2) * side;
            zox_tst_check(abs(at.x - x) <= 1 && abs(at.y) <= 1, "the town [%i] blocks away is at [%i %i], not [%i 0]",
                zox_tst_tm_blocks[i], at.x, at.y, x);
            const float alpha = zox_getv(marker, Alpha);
            zox_tst_check((alpha == 1) == (i == 2), "the town [%i] blocks away has alpha [%f]", zox_tst_tm_blocks[i], alpha);
        }
        zox_delete(zox_tst_tm_towns[2]);
    }
    return zox_tst_tm_frames >= 12;
}

static void zox_tst_map_town_markers_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_tm_marker(world, zox_tst_tm_towns[0])), "the closest town gone, the furthest isn't marked");
    const entity marker = zox_tst_tm_marker(world, zox_tst_tm_towns[3]);
    zox_tst_check(zox_valid(marker) && zox_getv(marker, Alpha) == 1, "the new closest town isn't the solid one");
    const entity skull = zox_get_child_by_id(world, zox_tst_tm_body, zox_id(MapDungeonMarker));
    zox_tst_check(zox_valid(skull) && zox_get_link(world, skull, MapPlaceLink) == zox_tst_tm_dungeon &&
        zox_get_link(world, skull, NodeGraphLink) == zox_get_link(world, element_style(world, zox_id(MapDungeonMarker)), NodeGraphLink), "the dungeon isn't marked with a skull");
}

void zox_tsts_map_town_markers(ecs* world) {
    (void) world;
    zox_tst_add("map_town_markers", zox_tst_map_town_markers_ready, zox_tst_map_town_markers_check, 10);
    zox_tst_set_setup("map_town_markers", NULL, 1);
}
