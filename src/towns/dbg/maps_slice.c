// A slice through the land (--maps-slice x,z,x,z: a line of blocks from a point to another), as tables the maps tool
//  draws from the side (bsh/tools/maps/slice.c): what's really there, read back from the chunks
//  - stream points along the line, everything round it at full detail
//  - slice.tsv, a row a block along: the land before anything is built on it, the water over it, its town map
//  - slice_runs.tsv, each column from the bottom up: a block, or what an open run is (sky with nothing over it, a cave, the
//    zone it's in, open), from one height to another; legend.tsv has the blocks' names and colours
byte maps_slice = 0;
int4 maps_slice_line;       // x, z to x, z
#define maps_slice_streamers_most 15

static inline int maps_slice_steps() {
    return int_max(int_max(abs(maps_slice_line.z - maps_slice_line.x), abs(maps_slice_line.w - maps_slice_line.y)), 1);
}

static inline int2 maps_slice_at(int i) {
    const float t = (float) i / maps_slice_steps();
    return (int2) { maps_slice_line.x + (int) roundf((maps_slice_line.z - maps_slice_line.x) * t),
        maps_slice_line.y + (int) roundf((maps_slice_line.w - maps_slice_line.y) * t) };
}

void maps_slice_stream(ecs* world, entity terrain) {
    const int length = octree_size(zox_getv(terrain, NodeDepth)), steps = maps_slice_steps();
    const float scale = zox_getv(terrain, BlockScale);
    const int count = int_clamp(steps / (length * terrain_lod_far) + 1, 1, maps_slice_streamers_most);
    for (int i = 0; i <= count; i++) {
        const int2 at = maps_slice_at(steps * i / count);
        const entity streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { at.x * scale, length * scale, at.y * scale });
        zox_setv(streamer, StreamerLevel, stream_level_tunk);
    }
}

static inline byte maps_slice_ready(ecs* world, entity terrain, int* done, int* total) {
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    *done = 0;
    *total = maps_slice_steps() + 1;
    for (int i = 0; i < *total; i++) {
        const int2 at = maps_slice_at(i);
        const entity region = int2_hashmap_get(zox_get(terrain, RegionLinks)->value,
            block_position_to_region_position(at, zox_getv(terrain, NodeDepth)));
        *done += zox_valid(region) && maps_dump_region_done(world, region) && tunk_map_colors(world,
            int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { floor_div(at.x, length), floor_div(at.y, length) }));
    }
    return *done == *total;
}

// the zone a column is in, named by its placer without its id (dungeon_10x20), "open" if none
static void maps_slice_zone(ecs* world, entity region, int2 at, char* name, int size) {
    snprintf(name, size, "open");
    iter it = zox_children(world, region);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            const char* named = zox_get_name(e);
            if (!named || !zox_has(e, PlacementZone) || !zox_has(e, ZoneSize)) {
                continue;
            }
            const int2 center = zox_getv(e, BlockPosition2);
            const byte2 zone = zox_getv(e, ZoneSize);
            if (abs(at.x - center.x) <= zone.x / 2 && abs(at.y - center.y) <= zone.y / 2) {
                snprintf(name, size, "%.*s", (int) strcspn(named, "_"), named);
            }
        }
    }
}

void maps_slice_write(ecs* world, entity terrain) {
    const int length = octree_size(zox_getv(terrain, NodeDepth)), top = render_distance_y * length;
    MapsPlan p = { .world = world, .terrain = terrain, .scale = 1, .sea = terrain_sea_height * render_distance_y, .top = top - 1 };
    zox_mkdirs(maps_dump_out);
    maps_legend_write(world, terrain, 1, 0, p.top);
    FILE* columns = maps_plan_table("slice", "along\tx\tz\tground\twater\tmap");
    FILE* runs = maps_plan_table("slice_runs", "along\tfrom\tto\tkind\tblock");
    const int count = terrain_heights_begin(world, terrain, &p.heights) ? maps_slice_steps() + 1 : 0;
    for (int i = 0; i < count && columns && runs; i++) {
        const int2 at = maps_slice_at(i);
        const entity region = int2_hashmap_get(zox_get(terrain, RegionLinks)->value,
            block_position_to_region_position(at, zox_getv(terrain, NodeDepth)));
        const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { floor_div(at.x, length), floor_div(at.y, length) });
        const byte lod = zox_valid(tunk) ? zox_getv(tunk, TunkLod) : 0;
        const int cell = length / octree_size(lod);
        const byte2 column = { (at.x - floor_div(at.x, length) * length) / cell, (at.y - floor_div(at.y, length) * length) / cell };
        fprintf(columns, "%i\t%i\t%i\t%i\t%i\t%i\n", i, at.x, at.y, maps_plan_ground(&p, at),
            terrain_water_level_at(&p.heights, at, p.sea), zox_valid(tunk) ? getv_TownMap(zox_get(tunk, TownMap), lod, column) : 0);
        CaveSegments caves = { 0 };
        cave_segments_in(world, region, (int3) { at.x, -top, at.y }, (int3) { at.x, top, at.y }, &caves);
        char zone[32];
        maps_slice_zone(world, region, at, zone, sizeof(zone));
        int highest = top - 1;
        while (highest > -top && !terrain_voxel_at(world, terrain, (int3) { at.x, highest, at.y })) {
            highest--;
        }
        const char* last = NULL;
        int last_voxel = 0, from = -top;
        for (int y = -top; y <= top; y++) {
            const int voxel = y < top ? terrain_voxel_at(world, terrain, (int3) { at.x, y, at.y }) : 0;
            const char* kind = y == top ? NULL : voxel < 0 ? "missing" : voxel ? "block" : y > highest ? "sky" :
                cave_voxel_open(&caves, (int3) { at.x, y, at.y }, 1) ? "cave" : zone;
            if (last && (kind != last || voxel != last_voxel)) {
                fprintf(runs, "%i\t%i\t%i\t%s\t%i\n", i, from, y - 1, last, last_voxel);
                from = y;
            }
            last = kind;
            last_voxel = voxel;
        }
        dispose_CaveSegments(&caves);
    }
    if (columns) {
        fclose(columns);
    }
    if (runs) {
        fclose(runs);
    }
    zox_log("[maps] a slice of [%i] blocks from [%i %i] to [%i %i], seed [%li], in [%s]", count, maps_slice_line.x, maps_slice_line.y,
        maps_slice_line.z, maps_slice_line.w, (long) maps_dump_seed, maps_dump_out);
}
