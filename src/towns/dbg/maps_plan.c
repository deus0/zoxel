// What the regions plan, beside their maps (--maps): the data chunks and tunks are drawn from, as tables and a picture
//  - <out>/*.tsv, a header row each, blocks everywhere: zones (towns with their gates, mountains, dungeons), caves
//    (tunnels' segments), nodes and highways (a road, or why it was left out), along (each road a pixel at a time: its
//    ground, water, deck, what its tunk drew, the tunnel under it)
//  - plan.bmp: all of it over the heights, a road's colour how its deck lies on the ground
//  - bsh/tools/maps/roads.c sums up along.tsv and draws roads from the side
#define maps_plan_lift 2    // a deck this far over or under its ground is drawn as filled or cut

typedef struct {
    ecs* world;
    entity terrain;
    byte* image;
    int side;
    int2 low;           // its first block
    int scale;          // blocks a pixel
    int sea;
    int top;            // the world's highest block
    TerrainHeights heights;
    FILE* roads;
    FILE* along;
    int road;           // the roads written, the next one's id
} MapsPlan;

static inline void maps_plan_dot(MapsPlan* p, int2 at, int half, color c) {
    half /= p->scale;
    for (int y = -half; y <= half; y++)
    for (int x = -half; x <= half; x++) {
        maps_dump_set(p->image, p->side, (at.x - p->low.x) / p->scale + x, (at.y - p->low.y) / p->scale + y, c);
    }
}

// a line, dash blocks drawn and as many left out (0 whole)
static inline void maps_plan_line(MapsPlan* p, int2 a, int2 b, int half, int dash, color c) {
    const int steps = int_max(int_max(abs(b.x - a.x), abs(b.y - a.y)), 1);
    for (int i = 0; i <= steps; i++) {
        if (!dash || (i / dash) % 2 == 0) {
            maps_plan_dot(p, (int2) { a.x + (b.x - a.x) * i / steps, a.y + (b.y - a.y) * i / steps }, half, c);
        }
    }
}

static inline void maps_plan_rect(MapsPlan* p, int2 center, int2 half, color c) {
    const int2 a = int2_sub(center, half), b = int2_add(center, half);
    maps_plan_line(p, a, (int2) { b.x, a.y }, 0, 0, c);
    maps_plan_line(p, a, (int2) { a.x, b.y }, 0, 0, c);
    maps_plan_line(p, (int2) { b.x, a.y }, b, 0, 0, c);
    maps_plan_line(p, (int2) { a.x, b.y }, b, 0, 0, c);
}

static inline void maps_plan_circle(MapsPlan* p, int2 center, int radius, color c) {
    for (int i = 0; i < radius * 8; i++) {
        const float a = i * 2 * (float) M_PI / (radius * 8);
        maps_plan_dot(p, (int2) { center.x + (int) roundf(cosf(a) * radius), center.y + (int) roundf(sinf(a) * radius) }, 0, c);
    }
}

// the ground at a column before anything is built on it, its region's mountains on it
static int maps_plan_ground(const MapsPlan* p, int2 at) {
    ecs* world = p->world;
    int ground = terrain_height_at(&p->heights, at);
    const entity region = int2_hashmap_get(zox_get(p->terrain, RegionLinks)->value,
        block_position_to_region_position(at, zox_getv(p->terrain, NodeDepth)));
    iter it = zox_children(world, region);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Mountain)) {
                const MountainShape mountain = mountain_shape_of(world, it.entities[i]);
                ground = mountain_ground_at(&mountain, at, ground, p->top);
            }
        }
    }
    return ground;
}

// a road from its points (x, its deck, z), a row a block: its state is why it was left out, NULL if it's drawn
static void maps_plan_road(MapsPlan* p, const char* kind, const int3* points, int count, const char* left_out) {
    ecs* world = p->world;
    const int length = octree_size(zox_getv(p->terrain, NodeDepth));
    const int3 first = points[0], last = points[count - 1];
    const int2 region = block_position_to_region_position((int2) { first.x, first.z }, zox_getv(p->terrain, NodeDepth));
    fprintf(p->roads, "%i\t%s\t%i\t%i\t%i\t%i\t%i\t%i\t%i\t%s\n", p->road, kind, region.x, region.y, first.x, first.z, last.x, last.z,
        count, left_out ? left_out : "drawn");
    int walked = 0;
    for (int k = 0; k + 1 < count; k++) {
        const int3 a = points[k], b = points[k + 1];
        if (left_out) {
            if (p->scale == 1) {
                maps_plan_line(p, (int2) { a.x, a.z }, (int2) { b.x, b.z }, 0, 4, (color) { 150, 40, 40, 255 });
            }
            continue;
        }
        // many regions: its way alone in the picture, a row every few blocks
        if (p->scale > 1) {
            maps_plan_line(p, (int2) { a.x, a.z }, (int2) { b.x, b.z }, 0, 0, (color) { 255, 170, 60, 255 });
        }
        CaveSegments caves = { 0 };
        const int3 low = { int_min(a.x, b.x), -p->top, int_min(a.z, b.z) }, high = { int_max(a.x, b.x), p->top, int_max(a.z, b.z) };
        const int2 ends[2] = { block_position_to_region_position((int2) { a.x, a.z }, zox_getv(p->terrain, NodeDepth)),
            block_position_to_region_position((int2) { b.x, b.z }, zox_getv(p->terrain, NodeDepth)) };
        for (byte e2 = 0; p->scale == 1 && e2 < 1 + !int2_equals(ends[0], ends[1]); e2++) {
            cave_segments_in(world, int2_hashmap_get(zox_get(p->terrain, RegionLinks)->value, ends[e2]), low, high, &caves);
        }
        const int steps = int_max(int_max(abs(b.x - a.x), abs(b.z - a.z)), 1);
        for (int i = k > 0; i <= steps; i += p->scale, walked += p->scale) {
            const float t = (float) i / steps;
            const int2 at = { (int) roundf(a.x + (b.x - a.x) * t), (int) roundf(a.z + (b.z - a.z) * t) };
            const int deck = (int) roundf(a.y + (b.y - a.y) * t);
            const int ground = maps_plan_ground(p, at), water = terrain_water_level_at(&p->heights, at, p->sea);
            // the highest tunnel under it: its roof and its floor (many regions: not looked for)
            int roof = p->scale == 1 ? ground + 1 : -p->top, floor;
            while (roof > -p->top && !cave_voxel_open(&caves, (int3) { at.x, roof, at.y }, 1)) {
                roof--;
            }
            for (floor = roof; floor > -p->top && cave_voxel_open(&caves, (int3) { at.x, floor - 1, at.y }, 1); floor--) { }
            // what its tunk drew there
            const entity tunk = int2_hashmap_get(zox_get(p->terrain, TunkLinks)->value, (int2) { floor_div(at.x, length), floor_div(at.y, length) });
            int drawn = -1, map = -1, lod = -1;
            if (zox_valid(tunk) && !zox_has(tunk, Generating)) {
                lod = zox_getv(tunk, TunkLod);
                const int cell = length / octree_size(lod);
                const byte2 column = { (at.x - floor_div(at.x, length) * length) / cell, (at.y - floor_div(at.y, length) * length) / cell };
                drawn = getv_HeightMap(zox_get(tunk, HeightMap), lod, column);
                map = getv_TownMap(zox_get(tunk, TownMap), lod, column);
            }
            fprintf(p->along, "%i\t%i\t%i\t%i\t%i\t%i\t%i\t%i\t%i\t%i\t", p->road, walked, at.x, at.y, ground, water, deck, drawn, map, lod);
            fprintf(p->along, roof > -p->top ? "%i\t%i\n" : "\t\n", roof, floor);
            if (p->scale == 1) {
                maps_plan_dot(p, at, 1, ground < water ? (color) { 60, 230, 255, 255 } :
                    deck > ground + maps_plan_lift ? (color) { 255, 220, 60, 255 } :
                    deck < ground - maps_plan_lift ? (color) { 255, 70, 50, 255 } : (color) { 90, 220, 90, 255 });
            }
        }
        dispose_CaveSegments(&caves);
    }
    p->road++;
}

// a region's lattice links and its towns' (fun/highways.c), drawn or why not
static void maps_plan_highways(MapsPlan* p, int2 region, FILE* nodes) {
    ecs* world = p->world;
    const int blocks = maps_dump_region_blocks(world, p->terrain);
    const int2 low = int2_scale1(region, blocks);
    Highways h;
    highways_begin(&h, world, p->terrain, low);
    const int cells = blocks / highway_spacing;
    for (int y = 0; y < cells; y++)
    for (int x = 0; x < cells; x++) {
        const int2 cell = { low.x / highway_spacing + x, low.y / highway_spacing + y };
        int2 a;
        const byte kept = highway_node(&h, cell, &a);
        fprintf(nodes, "%i\t%i\t%i\t%i\t%s\n", region.x, region.y, a.x, a.y, kept ? "kept" : "left out");
        const byte links = highway_links(h.seed, cell);
        for (byte k = 0; k < 2; k++) {
            if (!(links & (1 << k))) {
                continue;
            }
            int2 b;
            const byte clear_end = highway_node(&h, (int2) { cell.x + !k, cell.y + k }, &b);
            const char* left_out = !kept || !clear_end ? "node" : !highway_clear_over(&h, a, b, 1) ? "town" :
                !highway_clear(&h, a, b) ? "mountain" : NULL;
            const int3 points[2] = { { a.x, highway_ground(&p->heights, p->sea, a), a.y }, { b.x, highway_ground(&p->heights, p->sea, b), b.y } };
            maps_plan_road(p, "link", points, 2, left_out);
        }
        if (p->scale == 1) {
            maps_plan_dot(p, a, 2, kept ? color_white : (color) { 150, 40, 40, 255 });
        }
    }
    HighwayRegion* r = highway_region(&h, low);
    for (byte i = 0; r && i < r->count; i++) {
        highway_town_gate(world, &r->towns[i]);
        const int2 gate = int2_add(r->towns[i].gate, build_turn(r->towns[i].gate_side, 0, 1));
        int2 out, node = gate;
        const byte linked = highway_town_link(&h, &r->towns[i], &out, &node);
        const int3 points[3] = { { gate.x, highway_ground(&p->heights, p->sea, gate), gate.y },
            { out.x, highway_ground(&p->heights, p->sea, out), out.y }, { node.x, highway_ground(&p->heights, p->sea, node), node.y } };
        maps_plan_road(p, "town", points, 3, linked ? NULL : "no way");
    }
}

static void maps_plan_zones(MapsPlan* p, entity region, int2 at, FILE* zones, FILE* caves) {
    ecs* world = p->world;
    int worm = 0;
    iter it = zox_children(world, region);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            const CaveSegments* segments = zox_get(e, CaveSegments);
            for (int j = 0; segments && j < segments->length; j++) {
                const CaveSegment s = segments->value[j];
                fprintf(caves, "%i\t%i\t%i\t%i\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\n", at.x, at.y, worm, zox_has(e, CaveMouth),
                    s.start.x, s.start.y, s.start.z, s.end.x, s.end.y, s.end.z, s.radius);
                if (p->scale > 1) {
                    continue;
                }
                maps_plan_line(p, (int2) { (int) s.start.x, (int) s.start.z }, (int2) { (int) s.end.x, (int) s.end.z }, 0, 0, (color) { 170, 110, 60, 255 });
            }
            if (segments) {
                worm++;
                if (zox_has(e, CaveMouth) && p->scale == 1) {
                    maps_plan_dot(p, (int2) { (int) segments->value[0].start.x, (int) segments->value[0].start.z }, 3, (color) { 230, 150, 70, 255 });
                }
            }
            if (!zox_has(e, PlacementZone)) {
                continue;
            }
            // a zone is named by its placer (town_10x20): its kind without naming modules that load after this one
            const int2 center = zox_getv(e, BlockPosition2);
            const char* name = zox_get_name(e);
            const int named = name ? (int) strcspn(name, "_") : 0;
            const byte town = zox_has(e, Town), circle = zox_has(e, Radius);
            const int2 gate = town ? town_gate_point(world, e) : center;
            const byte2 size = circle ? byte2_single(zox_getv(e, Radius)) : zox_getv(e, ZoneSize);
            fprintf(zones, "%i\t%i\t%.*s\t%i\t%i\t%i\t%i\t%i\t", at.x, at.y, named, name ? name : "", center.x, center.y, size.x, size.y,
                maps_plan_ground(p, center));
            fprintf(zones, town ? "%i\t%i\n" : "\t\n", gate.x, gate.y);
            if (circle) {
                maps_plan_circle(p, center, size.x, (color) { 235, 235, 235, 255 });
            } else {
                maps_plan_rect(p, center, (int2) { size.x / 2, size.y / 2 }, town ? (color) { 200, 170, 255, 255 } : (color) { 220, 60, 220, 255 });
            }
            if (town) {
                maps_plan_dot(p, gate, 3, (color) { 220, 80, 80, 255 });
            }
        }
    }
}

#define maps_plan_zones_columns "region_x\tregion_z\tkind\tx\tz\tsize_x\tsize_z\tground\tgate_x\tgate_z"
#define maps_plan_caves_columns "region_x\tregion_z\tworm\tmouth\tx\ty\tz\tend_x\tend_y\tend_z\tradius"
#define maps_plan_nodes_columns "region_x\tregion_z\tx\tz\tstate"
#define maps_plan_roads_columns "id\tkind\tregion_x\tregion_z\tx\tz\tend_x\tend_z\tpoints\tstate"
#define maps_plan_along_columns "id\talong\tx\tz\tground\twater\tdeck\tdrawn\tmap\tlod\ttunnel_roof\ttunnel_floor"

static FILE* maps_plan_table(const char* name, const char* columns) {
    char path[640];
    snprintf(path, sizeof(path), "%s/%s.tsv", maps_dump_out, name);
    FILE* file = fopen(path, "w");
    if (!file) {
        zox_loge("[maps] couldn't write [%s]", path);
        return NULL;
    }
    fprintf(file, "%s\n", columns);
    return file;
}

// the 3 x 3 regions' tables, and their picture over the heights map (rgb, a pixel a block, drawn over)
void maps_plan_write(ecs* world, entity terrain, byte* image, int side) {
    const int blocks = maps_dump_region_blocks(world, terrain);
    MapsPlan p = { .world = world, .terrain = terrain, .image = image, .side = side, .low = int2_single(-blocks), .scale = 1,
        .sea = terrain_sea_height * render_distance_y, .top = render_distance_y * octree_size(zox_getv(terrain, NodeDepth)) - 1 };
    FILE* zones = maps_plan_table("zones", maps_plan_zones_columns);
    FILE* caves = maps_plan_table("caves", maps_plan_caves_columns);
    FILE* nodes = maps_plan_table("nodes", maps_plan_nodes_columns);
    p.roads = maps_plan_table("highways", maps_plan_roads_columns);
    p.along = maps_plan_table("along", maps_plan_along_columns);
    if (zones && caves && nodes && p.roads && p.along && terrain_heights_begin(world, terrain, &p.heights)) {
        const RegionLinks* regions = zox_get(terrain, RegionLinks);
        for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            maps_plan_zones(&p, int2_hashmap_get(regions->value, (int2) { x, y }), (int2) { x, y }, zones, caves);
        }
        for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            maps_plan_highways(&p, (int2) { x, y }, nodes);
        }
        for (int k = 0; k < maps_dump_regions; k++) {
            maps_plan_line(&p, (int2) { (k - 1) * blocks, -blocks }, (int2) { (k - 1) * blocks, blocks * 2 }, 0, 0, color_white);
            maps_plan_line(&p, (int2) { -blocks, (k - 1) * blocks }, (int2) { blocks * 2, (k - 1) * blocks }, 0, 0, color_white);
        }
        maps_dump_save("plan", image, side);
        zox_log("[maps] [%i] roads planned", p.road);
    }
    FILE* files[] = { zones, caves, nodes, p.roads, p.along };
    for (byte i = 0; i < 5; i++) {
        if (files[i]) {
            fclose(files[i]);
        }
    }
}
