// A terrain's regions' SimulationLods (regions/fun/lods.c), by their closest streamer: when one spawned or a streamer
//  went into another region (UpdateRegionLods), not each frame. Only those that change are set, what follows a
//  region's lod reacts to that
void region_lods_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RegionLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RegionLinks, regions);
        int2 points[terrain_streamers_max];
        const byte count = terrain_stream_points(world, query, e, 0, points);
        for (byte k = 0; k < count; k++) {
            points[k] = tunk_position_to_region_position(points[k]);
        }
        for (uint bucket = 0; bucket < regions->value->size; bucket++) {
            for (const int2_hashmap_pair* pair = regions->value->data[bucket]; pair; pair = pair->next) {
                const entity region = pair->value;
                const byte lod = disable_terrain_lods ? 0 : !count ? region_lod_none :
                    region_simulation_lod(terrain_stream_distance(zox_getv(region, RegionPosition), INT32_MAX, points, count));
                if (zox_getv(region, SimulationLod) != lod) {
                    zox_setv(region, SimulationLod, lod);
                }
            }
        }
        zox_remove(e, UpdateRegionLods);
    }
    zox_sys_on_end();
} zoxd_system(region_lods_system);
