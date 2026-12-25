// the towns closest to a map's player marked on it (maps/sys/place_marker.c), small squares, and their portal houses,
//  doorways: only those on it, its town's square is on the edge for one that isn't
#define map_town_pixels 5
#define map_portal_pixels 7

void zox_styles_towns(ecs* world) {
    spawn_map_place_style(world, zox_id(MapTownMarker), (color) { 220, 220, 220, 240 }, (color) { 50, 50, 50, 233 }, texture_graph_fill);
    spawn_map_place_style(world, zox_id(MapPortalMarker), portal_house_color, (color) { 30, 20, 50, 233 }, spawn_texture_graph_doorway(world));
}

void map_town_marker_system(iter* it) {
    zox_sys_on_begin();
    map_place_markers(it, zox_id(MapTownMarker), map_town_pixels, 1);
    zox_sys_on_end();
} zoxd_system(map_town_marker_system);

void map_portal_marker_system(iter* it) {
    zox_sys_on_begin();
    map_place_markers(it, zox_id(MapPortalMarker), map_portal_pixels, 0);
    zox_sys_on_end();
} zoxd_system(map_portal_marker_system);
