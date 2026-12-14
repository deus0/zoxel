// the map's player: turned as they face, where they are on the view as drawn (its middle, unless a big map's
//  panned off them: map_view_pixel), on its edge when off it
void map_arrow_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(LocalRotation2);
    zox_sys_out(LayoutPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(LocalRotation2, rotation);
        zox_sys_o(LayoutPosition, position);
        entity player = zox_get_link(world, e, PlayerLink);
        if (!zox_valid(player)) {
            continue;
        }
        entity character = zox_get_link(world, player, CharacterLink);
        if (!zox_valid(character)) {
            continue;
        }
        const entity body = zox_get_parent(world, e);
        const entity map = zox_valid(body) ? zox_get_parent(world, body) : 0;
        const entity view = zox_valid(body) ? zox_get_child_by_id(world, body, zox_id(MapView)) : 0;
        const entity terrain = zox_valid(map) ? zox_get_link(world, map, TerrainLink) : 0;
        if (zox_valid(view) && zox_valid(terrain) && zox_has(view, ListPannable) && zox_getv(view, TextureSize).x > 0) {
            const float scale = zox_getv(terrain, BlockScale);
            const float3 p = zox_getv(character, Position3D);
            const float2 at = map_view_pixel(world, view, (float2) { p.x / scale, p.z / scale }, (float2) { p.x / scale, p.z / scale });
            const int2 half = int2_divide1(zox_getv(view, LayoutSize), 2);
            const int2 next = { int_clamp((int) roundf(at.x), -half.x, half.x), int_clamp((int) roundf(at.y), -half.y, half.y) };
            if (!int2_equals(position->value, next)) {
                position->value = next;
            }
        }
        float4 rotation3 = zox_getv(character, Rotation3D);
        float3 euler = quaternion_to_euler(rotation3);
        if (zox_maps_flip_z) {
            // euler.x = 180 * degrees_to_radians;
            // euler.y += 90 * degrees_to_radians;
            // euler.y = - euler.y + 180 * degrees_to_radians;
            // flip x axis
            euler.y += 180 * degrees_to_radians;
        }
        rotation->value = euler.y; //  + 180 * degrees_to_radians;
        if (dbg_log) {
            zox_log("Map Arrow [%s] Rotation Set [%f]",
                zox_getn(e),
                rotation->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(map_arrow_system);
