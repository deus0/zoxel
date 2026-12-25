// the dungeons closest to a map's player marked on it (maps/sys/place_marker.c), skulls
#define map_dungeon_pixels 7

void zox_styles_dungeons(ecs* world) {
    spawn_map_place_style(world, zox_id(MapDungeonMarker), (color) { 230, 230, 230, 240 }, (color) { 30, 30, 30, 233 }, spawn_texture_graph_skull(world));
}

void map_dungeon_marker_system(iter* it) {
    zox_sys_on_begin();
    map_place_markers(it, zox_id(MapDungeonMarker), map_dungeon_pixels, 1);
    zox_sys_on_end();
} zoxd_system(map_dungeon_marker_system);
