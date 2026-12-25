// Towns' portals open while someone's by one (town_portals_reach): the region it leads to is loaded for it (a
//  PortalScout, that and those round it, none of its land), then the two are linked
//  - its land's the portal's to load, nearer (portals/sys/stream.c)
//  - nobody by it, its scout goes, and that region with it unless something else needs it. The portal in it gone, this
//    one's shut, till next time
//  - a portal gone with its wall leads nowhere: its house looks for no other

static inline entity region_portal_house(ecs* world, entity region) {
    if (!zox_valid(region)) {
        return 0;
    }
    iter it = zox_children(world, region);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity house = zox_has(it.entities[i], Town) ? zox_get_child_by_id(world, it.entities[i], zox_id(PortalHouse)) : 0;
            if (house) {
                zox_children_end(it);
                return house;
            }
        }
    }
    return 0;
}

// is a camera that loads its land near a place, seen from above (it: its system's, its query the cameras)
static byte town_portal_near(ecs* world, const iter* it, entity terrain, float2 here, float reach) {
    byte near_it = 0;
    zox_sys_query_or(0);
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(Position3D);
        zox_sys_in_2(StreamerLevel);
        for (int j = 0; j < it2.count; j++) {
            zox_sys_i_2(Position3D, eye);
            zox_sys_i_2(StreamerLevel, level);
            near_it |= level->value >= stream_level_tunk && zox_get_link(world, it2.entities[j], StreamLink) == terrain &&
                hypotf(eye->value.x - here.x, eye->value.z - here.y) < reach;
        }
    }
    zox_sys_query_end();
    return near_it;
}

void town_portals_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BlockPosition2);
    zox_sys_in(PortalRegion);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BlockPosition2, position);
        zox_sys_i(PortalRegion, to);
        const entity portal = zox_get_child_by_id(world, e, zox_id(Portal));
        const entity scout = zox_get_child_by_id(world, e, zox_id(PortalScout));
        const entity region = zox_get_parent(world, zox_get_parent(world, e));
        const entity terrain = zox_valid(region) ? zox_get_parent(world, region) : 0;
        if (!zox_valid(terrain) || !zox_has(terrain, RegionLinks)) {
            continue;
        }
        const float scale = zox_getv(terrain, BlockScale);
        const float2 here = { position->value.x * scale, position->value.y * scale };
        const float reach = zox_valid(scout) ? town_portals_reach * 1.25f : town_portals_reach;
        if (!zox_valid(portal) || !town_portal_near(world, it, terrain, here, reach)) {
            if (zox_valid(scout)) {
                zox_delete(scout);
            }
            continue;
        }
        if (!zox_valid(scout)) {
            const int2 first = region_position_to_block_position(to->value, zox_getv(terrain, NodeDepth));
            const float half = region_dividor * octree_size(zox_getv(terrain, NodeDepth)) * 0.5f;
            const entity streamer = spawn_streamer(world, prefab_streamer, terrain,
                (float3) { (first.x + half) * scale, 0, (first.y + half) * scale });
            zox_add(streamer, PortalScout);
            zox_set_parent(world, streamer, e);
        }
        const entity house = region_portal_house(world, int2_hashmap_get(zox_get(terrain, RegionLinks)->value, to->value));
        const entity other = zox_valid(house) ? zox_get_child_by_id(world, house, zox_id(Portal)) : 0;
        if (zox_valid(other) && zox_get_link(world, portal, PortalLink) != other) {
            portals_link(world, portal, other);
        }
    }
    zox_sys_on_end();
} zoxd_system(town_portals_system);
