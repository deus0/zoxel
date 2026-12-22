#define zox_region_stream_budget_ms 1.0   // spawning them a frame (a terrain)

// The regions within region_far of a terrain's streamers, spawned nearest first (StreamRegions: a streamer went into
//  another region). Those its tunks need come with them (stream.c), this is for land simulated or drawn far past them
void region_stream_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(NodeDepth);
    zox_sys_out(RegionLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_i(NodeDepth, depth);
        zox_sys_o(RegionLinks, regions);
        const double budget_start = get_time_ms();
        int2 points[terrain_streamers_max];
        const byte count = terrain_stream_points(world, query, e, 0, points);
        byte done = 1;
        for (int ring = 0; ring <= region_far && done; ring++) {
            for (byte k = 0; k < count && done; k++) {
                const int2 middle = tunk_position_to_region_position(points[k]);
                for (int y = -ring; y <= ring && done; y++) {
                    // a ring's rows: the first and last whole, the others their two ends
                    for (int x = -ring; x <= ring && done; x += abs(y) == ring || !ring ? 1 : ring * 2) {
                        terrain_region_ensure(world, e, regions, seed->value, int2_add(middle, (int2) { x, y }), depth->value,
                            octree_size(depth->value));
                        done = get_time_ms() - budget_start < zox_region_stream_budget_ms;
                    }
                }
            }
        }
        if (done) {
            zox_remove(e, StreamRegions);
        }
    }
    zox_sys_query_end();
    zox_sys_on_end();
} zoxd_system(region_stream_system);
