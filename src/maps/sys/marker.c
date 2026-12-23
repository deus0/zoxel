// where a character is on a map's view from its player's (world positions), in pixels from its middle (map_view_pixel)
float2 map_view_offset(ecs* world, entity view, entity terrain, float3 from, float3 to) {
    const float scale = zox_getv(terrain, BlockScale);
    return map_view_pixel(world, view, (float2) { to.x / scale, to.z / scale }, (float2) { from.x / scale, from.z / scale });
}

// a marker's character: another player's (its PlayerLink), or an npc (its CharacterLink)
static inline entity map_marker_character(ecs* world, entity marker) {
    const entity player = zox_get_link(world, marker, PlayerLink);
    return zox_valid(player) ? zox_get_link(world, player, CharacterLink) : zox_get_link(world, marker, CharacterLink);
}

// a place off the map put on its edge, the way it is
static inline float2 map_marker_fit(float2 at, int2 view_size, int2 marker_size) {
    const float2 half = { view_size.x / 2.0f - marker_size.x / 2.0f, view_size.y / 2.0f - marker_size.y / 2.0f };
    const float fit = fminf(at.x != 0 ? half.x / fabsf(at.x) : 1e9f, at.y != 0 ? half.y / fabsf(at.y) : 1e9f);
    return fit < 1 ? (float2) { at.x * fit, at.y * fit } : at;
}

// the markers on a map (MapMarker): where their characters are from the map's player; off the map, on its edge the
//  way they are; another player's turned as they face (as the map's arrow)
void map_marker_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    zox_sys_out(LayoutPosition);
    zox_sys_out(LocalRotation2);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LayoutSize, marker_size);
        zox_sys_o(LayoutPosition, position);
        zox_sys_o(LocalRotation2, rotation);
        const entity body = zox_get_parent(world, e);
        const entity map = zox_valid(body) ? zox_get_parent(world, body) : 0;
        const entity view = zox_valid(body) ? zox_get_child_by_id(world, body, zox_id(MapView)) : 0;
        const entity player = zox_valid(map) ? zox_get_link(world, map, PlayerLink) : 0;
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        const entity other_character = map_marker_character(world, e);
        const entity terrain = zox_valid(map) ? zox_get_link(world, map, TerrainLink) : 0;
        if (!zox_valid(view) || !zox_valid(character) || !zox_valid(other_character) || !zox_valid(terrain)) {
            continue;
        }
        // where they are on the view as it was drawn (a panned, zoomed big map too: map_view_pixel)
        if (zox_getv(view, TextureSize).x <= 0) {
            continue;
        }
        float2 at = map_view_offset(world, view, terrain, zox_getv(character, Position3D),
            zox_getv(other_character, Position3D));
        at = map_marker_fit(at, zox_getv(view, LayoutSize), marker_size->value);
        const int2 next = { (int) roundf(at.x), (int) roundf(at.y) };
        if (!int2_equals(position->value, next)) {
            position->value = next;
        }
        if (!zox_valid(zox_get_link(world, e, PlayerLink))) {
            continue;
        }
        float3 euler = quaternion_to_euler(zox_getv(other_character, Rotation3D));
        if (zox_maps_flip_z) {
            euler.y += 180 * degrees_to_radians;
        }
        rotation->value = euler.y;
    }
    zox_sys_on_end();
} zoxd_system(map_marker_system);
