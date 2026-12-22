// Regions on the terrain's stream queue (stream.c), the level over its tunks: queued as a streamer moves, those missing
//  round it to spawn, those whose detail changed to set. No tunk comes before the regions it needs (tst region_stream)

// the regions a streamer in a tunk column loads: those its tunks are in and those next to them (a tunk's highways reach
//  into its neighbours', towns/fun/highways.c), and any out to region_far
static inline void stream_region_window(int2 column, int2* low, int2* high) {
    const int2 here = tunk_position_to_region_position(column);
    const int2 first = tunk_position_to_region_position(int2_sub(column, int2_single(terrain_lod_far)));
    const int2 last = tunk_position_to_region_position(int2_add(column, int2_single(terrain_lod_far)));
    *low = (int2) { int_min(first.x - 1, here.x - region_far), int_min(first.y - 1, here.y - region_far) };
    *high = (int2) { int_max(last.x + 1, here.x + region_far), int_max(last.y + 1, here.y + region_far) };
}

// how far the closest tunk that needs a region is from a streamer, in tunks: one in it or in a region next to it
static inline int stream_region_distance(int2 region, const int2* points, byte count) {
    const int2 first = region_position_to_tunk_position(region);
    int closest = INT32_MAX;
    for (byte k = 0; k < count; k++) {
        const int x = int_max(first.x - points[k].x, points[k].x - first.x - region_dividor + 1);
        const int y = int_max(first.y - points[k].y, points[k].y - first.y - region_dividor + 1);
        closest = int_min(closest, int_max(x, y) - region_dividor);
    }
    return closest;
}

static inline byte stream_region_lod(int2 region, const int2* points, byte count) {
    int closest = INT32_MAX;
    for (byte k = 0; k < count; k++) {
        closest = int_min(closest, int2_distance(tunk_position_to_region_position(points[k]), region));
    }
    return disable_terrain_lods ? 0 : region_simulation_lod(closest);
}

static inline void stream_queue_region(TerrainSpawnQueue* queue, int2 region, const int2* points, byte count) {
    add_or_set_TerrainSpawnQueue(queue, (TerrainSpawnUpdate) {
        .position = region,
        .distance = stream_region_distance(region, points, count),
        .level = stream_level_region,
        .lod = stream_region_lod(region, points, count),
        .time = zox_current_time,
    });
}

static void stream_queue_regions(ecs* world, const int2_hashmap* regions, TerrainSpawnQueue* queue, const int2* points, byte count) {
    // still waiting from before the move
    for (size_t i = 0; i < queue->count; i++) {
        TerrainSpawnUpdate* update = &queue->ptr[i];
        if (update->level == stream_level_region) {
            update->distance = stream_region_distance(update->position, points, count);
            update->lod = stream_region_lod(update->position, points, count);
        }
    }
    for (byte k = 0; k < count; k++) {
        int2 low, high;
        stream_region_window(points[k], &low, &high);
        for (int y = low.y; y <= high.y; y++) for (int x = low.x; x <= high.x; x++) {
            if (!zox_valid(int2_hashmap_get(regions, (int2) { x, y }))) {
                stream_queue_region(queue, (int2) { x, y }, points, count);
            }
        }
    }
    for (uint bucket = 0; bucket < regions->size; bucket++) {
        for (const int2_hashmap_pair* pair = regions->data[bucket]; pair; pair = pair->next) {
            const int2 position = zox_getv(pair->value, RegionPosition);
            if (zox_getv(pair->value, SimulationLod) != stream_region_lod(position, points, count)) {
                stream_queue_region(queue, position, points, count);
            }
        }
    }
}

// a queued region's turn: spawned if it has none yet, its detail set. Returns it
static entity stream_region(ecs* world, entity terrain, RegionLinks* regions, lint seed, byte depth, int2 position, byte lod) {
    entity region = int2_hashmap_get(regions->value, position);
    if (!zox_valid(region)) {
        region = spawn_region(world, prefab_region, terrain, position_seed2(seed, position), position, int2_one,
            region_position_to_block_position(position, depth), int2_single(region_dividor * octree_size(depth)));
        zox_add(region, Generating);    // last: its modules' observers add their work (src/_/fun/generate.c)
        int2_hashmap_add(regions->value, position, region);
    }
    zox_setv(region, SimulationLod, lod);
    return region;
}
