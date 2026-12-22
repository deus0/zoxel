// The levels over tunks on the terrain's stream queue (stream.c), continents then regions: queued as a streamer moves,
//  those missing round it to spawn, those whose detail changed to set. Each comes before what needs it, a region before
//  its tunks, a continent before its regions, and is deleted once it is well out of range (tst region_stream)

// tunks along one of a level's
static inline int stream_level_size(byte level) {
    return level == stream_level_continent ? region_dividor * continent_dividor : region_dividor;
}

static inline int2 stream_area_position(int2 column, byte level) {
    const int2 region = tunk_position_to_region_position(column);
    return level == stream_level_continent ? region_position_to_continent_position(region) : region;
}

// a level's first area of the level under it
static inline int2 stream_area_first(int2 position, byte level) {
    return level == stream_level_continent ? continent_first_region(position) :
        (int2) { position.x * region_dividor, position.y * region_dividor };
}

// the regions a streamer in a tunk column loads: those its tunks are in and those next to them (a tunk's highways reach
//  into its neighbours', towns/fun/highways.c), and any out to region_far. The continents: those of them and of the
//  regions next to them (a region reads the cells round its own)
static inline void stream_area_window(int2 column, byte level, int2* low, int2* high) {
    const int2 here = tunk_position_to_region_position(column);
    const int2 first = tunk_position_to_region_position(int2_sub(column, int2_single(terrain_lod_far)));
    const int2 last = tunk_position_to_region_position(int2_add(column, int2_single(terrain_lod_far)));
    *low = (int2) { int_min(first.x - 1, here.x - region_far), int_min(first.y - 1, here.y - region_far) };
    *high = (int2) { int_max(last.x + 1, here.x + region_far), int_max(last.y + 1, here.y + region_far) };
    if (level == stream_level_continent) {
        *low = region_position_to_continent_position(int2_sub(*low, int2_single(1)));
        *high = region_position_to_continent_position(int2_add(*high, int2_single(1)));
    }
}

// how far the closest tunk that needs an area is from a streamer, in tunks: one in a region or in one next to it, and for
//  a continent one of a region that reads it
static inline int stream_area_distance(int2 position, byte level, const int2* points, byte count) {
    const int size = stream_level_size(level);
    const int reach = region_dividor * (stream_level_tunk - level);
    int2 first = stream_area_first(position, level);    // its first tunk
    if (level == stream_level_continent) {
        first = stream_area_first(first, stream_level_region);
    }
    int closest = INT32_MAX;
    for (byte k = 0; k < count; k++) {
        const int x = int_max(first.x - points[k].x, points[k].x - first.x - size + 1);
        const int y = int_max(first.y - points[k].y, points[k].y - first.y - size + 1);
        closest = int_min(closest, int_max(x, y) - reach);
    }
    return closest;
}

// by its distance in areas of its own size
static inline byte stream_area_lod(int2 position, byte level, const int2* points, byte count) {
    int closest = INT32_MAX;
    for (byte k = 0; k < count; k++) {
        closest = int_min(closest, int2_distance(stream_area_position(points[k], level), position));
    }
    return disable_terrain_lods ? 0 : region_simulation_lod(closest);
}

// past where anything streaming needs an area: a region further than its window, so one on its edge does not come and go
static inline byte stream_area_gone(int distance) {
    return distance > int_max(terrain_lod_far, region_far * region_dividor) + region_dividor;
}

static inline void stream_queue_area(TerrainSpawnQueue* queue, int2 position, byte level, const int2* points, byte count) {
    add_or_set_TerrainSpawnQueue(queue, (TerrainSpawnUpdate) {
        .position = position,
        .distance = stream_area_distance(position, level, points, count),
        .level = level,
        .lod = stream_area_lod(position, level, points, count),
        .time = zox_current_time,
    });
}

// a level's areas round the streamers: areas, those there by their positions
static void stream_queue_areas(ecs* world, const int2_hashmap* areas, TerrainSpawnQueue* queue, byte level,
    const int2* points, byte count)
{
    // still waiting from before the move
    for (size_t i = 0; i < queue->count; i++) {
        TerrainSpawnUpdate* update = &queue->ptr[i];
        if (update->level == level) {
            update->distance = stream_area_distance(update->position, level, points, count);
            update->lod = stream_area_lod(update->position, level, points, count);
        }
    }
    for (byte k = 0; k < count; k++) {
        int2 low, high;
        stream_area_window(points[k], level, &low, &high);
        for (int y = low.y; y <= high.y; y++) for (int x = low.x; x <= high.x; x++) {
            if (!zox_valid(int2_hashmap_get(areas, (int2) { x, y }))) {
                stream_queue_area(queue, (int2) { x, y }, level, points, count);
            }
        }
    }
    for (uint bucket = 0; bucket < areas->size; bucket++) {
        for (const int2_hashmap_pair* pair = areas->data[bucket]; pair; pair = pair->next) {
            const int2 position = level == stream_level_continent ? zox_getv(pair->value, ContinentPosition) :
                zox_getv(pair->value, RegionPosition);
            if (stream_area_gone(stream_area_distance(position, level, points, count)) ||
                zox_getv(pair->value, SimulationLod) != stream_area_lod(position, level, points, count))
            {
                stream_queue_area(queue, position, level, points, count);
            }
        }
    }
}

// an area out of range deleted with all in it, once nothing of the level under it (finer) is left there:
//  one kept for that is queued again as a streamer next moves
static void stream_area_unload(ecs* world, int2_hashmap* areas, const int2_hashmap* finer, byte level, int2 position) {
    const entity area = int2_hashmap_get(areas, position);
    if (!zox_valid(area)) {
        return;
    }
    const int2 first = stream_area_first(position, level);
    const int along = level == stream_level_continent ? continent_dividor : region_dividor;
    for (int y = 0; y < along; y++) for (int x = 0; x < along; x++) {
        if (zox_valid(int2_hashmap_get(finer, (int2) { first.x + x, first.y + y }))) {
            return;
        }
    }
    int2_hashmap_remove(areas, position);
    zox_delete(area);
}

// a queued continent's turn: spawned if there is none yet, its detail set. Returns it
static entity stream_continent(ecs* world, entity terrain, ContinentLinks* continents, lint seed, int2 position, byte lod) {
    entity continent = int2_hashmap_get(continents->value, position);
    if (!zox_valid(continent)) {
        continent = spawn_continent(world, prefab_continent, terrain, position_seed2(seed, position), position);
        zox_add(continent, Generating);     // last: its modules' observers add their work (src/_/fun/generate.c)
        int2_hashmap_add(continents->value, position, continent);
    }
    zox_setv(continent, SimulationLod, lod);
    return continent;
}

// a queued region's, on its continent
static entity stream_region(ecs* world, entity terrain, RegionLinks* regions, ContinentLinks* continents, lint seed,
    byte depth, int2 position, byte lod)
{
    entity region = int2_hashmap_get(regions->value, position);
    if (!zox_valid(region)) {
        // it came before it (stream_area_distance), unless the queue was cleared between (town_placer.c)
        const int2 continent_position = region_position_to_continent_position(position);
        entity continent = int2_hashmap_get(continents->value, continent_position);
        if (!zox_valid(continent)) {
            continent = stream_continent(world, terrain, continents, seed, continent_position, 0);
        }
        region = spawn_region(world, prefab_region, terrain, position_seed2(seed, position), position, int2_one,
            region_position_to_block_position(position, depth), int2_single(region_dividor * octree_size(depth)));
        zox_link(world, region, ContinentLink, continent);
        zox_add(region, Generating);    // last: its modules' observers add their work (src/_/fun/generate.c)
        int2_hashmap_add(regions->value, position, region);
    }
    zox_setv(region, SimulationLod, lod);
    return region;
}
