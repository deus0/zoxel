// tst: map_dungeon_marker, a dungeon by a map's player marked on it with a skull (map_dungeon_marker_system)
//  - bare: tst map_markers' map, a dungeon 20 blocks east of its player
static entity zox_tst_dm_body, zox_tst_dm_dungeon;
static int zox_tst_dm_frames = 0;

static byte zox_tst_map_dungeon_marker_ready(ecs* world) {
    if (++zox_tst_dm_frames == 1) {
        zox_tst_dm_body = zox_tst_mk_map(world);
        zox_tst_dm_dungeon = zox_new();
        zox_add(zox_tst_dm_dungeon, Dungeon);
        zox_setv(zox_tst_dm_dungeon, BlockPosition2, ((int2) { (int) (zox_tst_mk_origin.x / zox_tst_mk_scale) + 20,
            (int) (zox_tst_mk_origin.z / zox_tst_mk_scale) }));
    }
    return zox_tst_dm_frames >= 6;
}

static void zox_tst_map_dungeon_marker_check(ecs* world) {
    const entity marker = zox_get_child_by_id(world, zox_tst_dm_body, zox_id(MapDungeonMarker));
    zox_tst_check(zox_valid(marker), "the dungeon isn't marked");
    if (!zox_valid(marker)) {
        return;
    }
    const entity skull = zox_get_link(world, element_style(world, zox_id(MapDungeonMarker)), NodeGraphLink);
    zox_tst_check(zox_get_link(world, marker, MapPlaceLink) == zox_tst_dm_dungeon, "the marker isn't the dungeon's");
    zox_tst_check(skull && zox_get_link(world, marker, NodeGraphLink) == skull, "the marker isn't a skull");
}
