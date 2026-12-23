// the loaded towns closest to a map's player, a marker each (ins/town_marker.c), on the map's edge when off it; the
//  closest one solid, the others fainter
#define map_towns_shown 3

void map_town_marker_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    zox_sys_in(TextureSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LayoutSize, view_size);
        zox_sys_i(TextureSize, texels);
        const entity body = zox_get_parent(world, e);
        const entity map = zox_valid(body) ? zox_get_parent(world, body) : 0;
        const entity player = zox_valid(map) ? zox_get_link(world, map, PlayerLink) : 0;
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        const entity terrain = zox_valid(map) ? zox_get_link(world, map, TerrainLink) : 0;
        if (!zox_valid(character) || !zox_valid(terrain) || texels->value.x <= 0) {
            continue;
        }
        const float scale = zox_getv(terrain, BlockScale);
        const float3 at3 = zox_getv(character, Position3D);
        const float2 from = { at3.x / scale, at3.z / scale };
        entity towns[map_towns_shown] = { 0 };
        float2 places[map_towns_shown];
        float distances[map_towns_shown];
        int count = 0;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(BlockPosition2);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_e_2();
                zox_sys_i_2(BlockPosition2, position);
                const float2 place = int2_to_float2(position->value);
                const float dx = place.x - from.x, dy = place.y - from.y, distance = dx * dx + dy * dy;
                int k = count;
                while (k > 0 && distances[k - 1] > distance) {
                    k--;
                }
                if (k == map_towns_shown) {
                    continue;
                }
                count = int_min(count + 1, map_towns_shown);
                for (int l = count - 1; l > k; l--) {
                    towns[l] = towns[l - 1];
                    places[l] = places[l - 1];
                    distances[l] = distances[l - 1];
                }
                towns[k] = e2;
                places[k] = place;
                distances[k] = distance;
            }
        }
        entity markers[map_towns_shown];
        const int markers_count = zox_get_children_by_id(world, body, markers, map_towns_shown, zox_id(MapTownMarker));
        for (int j = 0; j < int_max(count, markers_count); j++) {
            if (j >= count) {
                zox_delete(markers[j]);
                continue;
            }
            const byte spawned = j >= markers_count;
            const entity marker = spawned ? spawn_map_town_marker(world, body) : markers[j];
            if (spawned || zox_get_link(world, marker, TownLink) != towns[j]) {
                zox_set_link(world, marker, TownLink, towns[j]);
            }
            const float2 at = map_marker_fit(map_view_pixel(world, e, places[j], from), view_size->value,
                spawned ? int2_single(5 * ui_scale) : zox_getv(marker, LayoutSize));
            const int2 next = { (int) roundf(at.x), (int) roundf(at.y) };
            if (spawned || !int2_equals(zox_getv(marker, LayoutPosition), next)) {
                zox_setv(marker, LayoutPosition, next);
            }
            const float alpha = j ? 0.5f : 1;
            if (spawned || !zox_has(marker, Alpha) || zox_getv(marker, Alpha) != alpha) {
                zox_setv(marker, Alpha, alpha);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(map_town_marker_system);
