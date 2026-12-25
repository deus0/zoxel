// --portals-map <folder>: which towns a world's portals join (fun/portal_pairs.c), as planned from its seed, over its land,
//  drawn as it starts, then quits (bsh/tools/portals.sh)
//  - portals_map.bmp: a dot a town, a bigger one a city, the two a pair joins in the same colour, grey for one with none
//  - portals_links.bmp: the same with a line from each to the other
//  - a region is portals_map_scale pixels, x right and z down, the world's middle in the middle; the faint grid's the
//    squares towns are paired by, the darker one their groups. A planned town its region has no dry room for isn't known
#define portals_map_scale 12
#define portals_map_groups 3        // groups a side, whole ones: a portal never leads out of its own
#define portals_map_squares (portals_map_groups * town_portals_group)
#define portals_map_regions (portals_map_squares * town_portals_side)

typedef struct {
    byte* rgb;
    int2 size;
} PortalsMap;

static void portals_map_mix(const PortalsMap* m, int x, int y, color_rgb c, float t) {
    if (x < 0 || y < 0 || x >= m->size.x || y >= m->size.y || t <= 0) {
        return;
    }
    byte* pixel = &m->rgb[((size_t) y * m->size.x + x) * 3];
    t = float_min(t, 1);
    pixel[0] += (c.r - pixel[0]) * t;
    pixel[1] += (c.g - pixel[1]) * t;
    pixel[2] += (c.b - pixel[2]) * t;
}

// a line, round at its ends: a dot from a point to itself
static void portals_map_line(const PortalsMap* m, float2 a, float2 b, float wide, color_rgb c) {
    const float2 way = float2_sub(b, a);
    const float length2 = float_max(way.x * way.x + way.y * way.y, 0.0001f);
    for (int y = float_min(a.y, b.y) - wide - 1; y <= float_max(a.y, b.y) + wide + 1; y++)
    for (int x = float_min(a.x, b.x) - wide - 1; x <= float_max(a.x, b.x) + wide + 1; x++) {
        const float t = clampf(((x - a.x) * way.x + (y - a.y) * way.y) / length2, 0, 1);
        portals_map_mix(m, x, y, c, wide + 0.5f - hypotf(x - a.x - way.x * t, y - a.y - way.y * t));
    }
}

// a pair's colour, its neighbours' far from it round the wheel
static color_rgb portals_map_color(int pair) {
    return hsv_to_color_rgb((float3) { fmodf(pair * 222.4922f, 360), pair % 2 ? 60 : 95, pair % 3 == 1 ? 75 : 100 });
}

// its lowest region
static int2 portals_map_low(void) {
    return town_portals_square_first(int2_single(-(portals_map_squares / 2)));
}

static float2 portals_map_at(int2 region) {
    const int2 at = int2_sub(region, portals_map_low());
    return (float2) { (at.x + 0.5f) * portals_map_scale, (at.y + 0.5f) * portals_map_scale };
}

static void portals_map_town(const PortalsMap* m, const PortalTown* town, color_rgb c) {
    const float2 at = portals_map_at(town->region);
    const float wide = town->settled == settled_city ? portals_map_scale * 0.42f : portals_map_scale * 0.26f;
    portals_map_line(m, at, at, wide + 2, (color_rgb) { 16, 16, 20 });
    portals_map_line(m, at, at, wide, c);
}

// its land, dark so the dots stand out, the squares' edges and the groups' on it
static void portals_map_land(const PortalsMap* m, ecs* world, uint seed) {
    const int square = town_portals_side * portals_map_scale, group = square * town_portals_group;
    const int2 low = portals_map_low();
    for (int i = 0; i < portals_map_regions * portals_map_regions; i++) {
        const int rx = i % portals_map_regions, ry = i / portals_map_regions;
        const color_rgb land = continent_sheet_land(continent_land_read(world, 0, seed, (int2) { low.x + rx, low.y + ry }));
        for (int p = 0; p < portals_map_scale * portals_map_scale; p++) {
            const int x = rx * portals_map_scale + p % portals_map_scale, y = ry * portals_map_scale + p / portals_map_scale;
            const float light = !(x % group && y % group) ? 0.15f : !(x % square && y % square) ? 0.5f : 0.65f;
            byte* pixel = &m->rgb[((size_t) y * m->size.x + x) * 3];
            pixel[0] = land.r * light;
            pixel[1] = land.g * light;
            pixel[2] = land.b * light;
        }
    }
}

// every pair, its lines or its dots; how many, towns without, and how many out of their square
static int3 portals_map_pairs(const PortalsMap* m, const PortalSquare* squares, const int2* others, byte dots) {
    const int half = portals_map_squares / 2;
    int3 counts = int3_zero;
    for (int i = 0; i < portals_map_squares * portals_map_squares; i++) {
        const PortalSquare* other = &squares[others[i].x + half + (others[i].y + half) * portals_map_squares];
        for (int k = 0; k < squares[i].count; k++) {
            const PortalTown* town = &squares[i].towns[k];
            const PortalTown* to = town_portals_other(&squares[i], other, k);
            if (!to) {
                counts.y++;
                if (dots) {
                    portals_map_town(m, town, (color_rgb) { 130, 130, 130 });
                }
                continue;
            }
            // once a pair, from its lower end
            if (to->region.y < town->region.y || (to->region.y == town->region.y && to->region.x < town->region.x)) {
                continue;
            }
            counts.z += !int2_equals(town_portals_square_at(town->region), town_portals_square_at(to->region));
            const color_rgb c = portals_map_color(counts.x++);
            if (dots) {
                portals_map_town(m, town, c);
                portals_map_town(m, to, c);
            } else {
                const float2 a = portals_map_at(town->region), b = portals_map_at(to->region);
                portals_map_line(m, a, b, 2, (color_rgb) { 16, 16, 20 });
                portals_map_line(m, a, b, 0.8f, c);
            }
        }
    }
    return counts;
}

static void portals_map_draw(ecs* world, const char* folder, uint seed) {
    const int side = portals_map_regions * portals_map_scale, half = portals_map_squares / 2;
    PortalsMap m = { malloc((size_t) side * side * 3), { side, side } };
    PortalSquare* squares = malloc(sizeof(PortalSquare) * portals_map_squares * portals_map_squares);
    int2 others[portals_map_squares * portals_map_squares];
    if (m.rgb && squares) {
        for (int i = 0; i < portals_map_squares * portals_map_squares; i++) {
            const int2 square = { i % portals_map_squares - half, i / portals_map_squares - half };
            town_portals_square(world, 0, seed, square, &squares[i]);
            others[i] = town_portals_square_other(world, 0, seed, square);
        }
        portals_map_land(&m, world, seed);
        const int3 counts = portals_map_pairs(&m, squares, others, 1);
        continent_sheet_save(folder, "portals_map", m.rgb, m.size);
        portals_map_pairs(&m, squares, others, 0);
        portals_map_pairs(&m, squares, others, 1);    // its dots over its lines
        continent_sheet_save(folder, "portals_links", m.rgb, m.size);
        zox_log("[portals] seed [%u], [%i x %i] regions: [%i] pairs, [%i] of them far off, [%i] towns without", seed, portals_map_regions,
            portals_map_regions, counts.x, counts.z, counts.y);
    }
    free(squares);
    free(m.rgb);
}

static void process_portals_map(ecs* world, char* args[]) {
    if (!strcmp(args[1], "--portals-map")) {
        const char* seed = getenv("zox_tst_seed");
        portals_map_draw(world, args[2], seed ? strtoul(seed, NULL, 10) : 666);
        engine_end();
    }
}
