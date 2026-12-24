// the towns closest to a map's player marked on it (maps/sys/place_marker.c), small squares
#define map_town_pixels 5

void zox_styles_towns(ecs* world) {
    spawn_map_place_style(world, zox_id(MapTownMarker), (color) { 220, 220, 220, 240 }, (color) { 50, 50, 50, 233 }, texture_graph_fill);
}

void map_town_marker_system(iter* it) {
    zox_sys_on_begin();
    map_place_markers(it, zox_id(MapTownMarker), map_town_pixels);
    zox_sys_on_end();
} zoxd_system(map_town_marker_system);
