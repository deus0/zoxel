// npcs on a map's view: a marker each (ins/npc_marker.c) while they're on it and alive, map_marker_system places them

// an npc's marker on a map's body, 0 if none
static inline entity map_npc_marker_on(ecs* world, entity npc, entity body) {
    zox_each_link(world, npc, MapMarkerLinks, marker) {
        if (zox_get_parent(world, marker) == body) {
            return marker;
        }
    }
    return 0;
}

// spawns an npc's marker as it comes into view, deletes it as it leaves (or dies)
static inline void map_npc_marker_set(ecs* world, entity body, entity npc, byte shown) {
    const entity marker = map_npc_marker_on(world, npc, body);
    if (!shown) {
        if (marker) {
            zox_delete(marker);
        }
    } else if (!marker) {
        spawn_map_npc_marker(world, body, npc);
    }
}

void map_npc_marker_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LayoutSize, view_size);
        const entity body = zox_get_parent(world, e);
        const entity map = zox_valid(body) ? zox_get_parent(world, body) : 0;
        const entity player = zox_valid(map) ? zox_get_link(world, map, PlayerLink) : 0;
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        const entity terrain = zox_valid(map) ? zox_get_link(world, map, TerrainLink) : 0;
        if (!zox_valid(character) || !zox_valid(terrain)) {
            continue;
        }
        const float3 from = zox_getv(character, Position3D);
        const float2 half = { view_size->value.x / 2.0f, view_size->value.y / 2.0f };
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position3D);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_e_2();
                zox_sys_i_2(Position3D, position);
                if (zox_valid(zox_get_link(world, e2, PlayerLink))) {
                    continue;
                }
                const float2 at = map_view_offset(world, e, terrain, from, position->value);
                map_npc_marker_set(world, body, e2,
                    !zox_has(e2, Dead) && fabsf(at.x) <= half.x && fabsf(at.y) <= half.y);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(map_npc_marker_system);
