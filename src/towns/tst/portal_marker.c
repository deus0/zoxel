// tst: map_portal_marker, a portal house on a map marked with a doorway (map_portal_marker_system), one off it isn't: its
//  town's marker is on the edge there
//  - bare: tst map_markers' map (64 pixels each way, 2 pixels a block), portal houses 20 blocks and 500 east of its player
static entity zox_tst_pmk_body, zox_tst_pmk_houses[2];
static int zox_tst_pmk_frames = 0;

static byte zox_tst_map_portal_marker_ready(ecs* world) {
    if (++zox_tst_pmk_frames == 1) {
        zox_tst_pmk_body = zox_tst_mk_map(world);
        for (byte i = 0; i < 2; i++) {
            zox_tst_pmk_houses[i] = zox_new();
            zox_add(zox_tst_pmk_houses[i], PortalHouse);
            zox_setv(zox_tst_pmk_houses[i], BlockPosition2, ((int2) { (int) (zox_tst_mk_origin.x / zox_tst_mk_scale) + (i ? 500 : 20),
                (int) (zox_tst_mk_origin.z / zox_tst_mk_scale) }));
        }
    }
    return zox_tst_pmk_frames >= 6;
}

static void zox_tst_map_portal_marker_check(ecs* world) {
    entity markers[4];
    const int count = zox_get_children_by_id(world, zox_tst_pmk_body, markers, 4, zox_id(MapPortalMarker));
    zox_tst_check(count == 1, "[%i] portal houses are marked, not the one on the map", count);
    if (count != 1) {
        return;
    }
    const entity doorway = zox_get_link(world, element_style(world, zox_id(MapPortalMarker)), NodeGraphLink);
    const int x = zox_getv(markers[0], LayoutPosition).x;
    zox_tst_check(zox_get_link(world, markers[0], MapPlaceLink) == zox_tst_pmk_houses[0], "the marker isn't the near one's");
    zox_tst_check(abs(x - 40 * (zox_maps_flip_x ? -1 : 1)) <= 1, "the marker's at [%i], not [40] pixels east", x);
    zox_tst_check(doorway && zox_get_link(world, markers[0], NodeGraphLink) == doorway, "the marker isn't a doorway");
}
