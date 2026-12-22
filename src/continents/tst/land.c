#define zox_tst_continent_seeds 200

typedef struct {
    byte land[32 * 32], uplift[32 * 32];
    byte2 climate[32 * 32];
    ContinentPlate plates[continent_plates_max];
    byte count;
} zox_tst_Continent;

static void zox_tst_continent_make(uint world_seed, int2 position, zox_tst_Continent* c) {
    ContinentPlate plates[continent_plates_near];
    const byte near = continent_plates_round(world_seed, position, plates);
    c->count = continent_plates_plan(world_seed, position, c->plates);
    for (int i = 0; i < 32 * 32; i++) {
        continent_land_at(plates, near, world_seed, position, (int2) { i % 32, i / 32 }, &c->land[i], &c->uplift[i]);
        c->climate[i] = continent_climate_plan(plates, near, world_seed, position, (int2) { i % 32, i / 32 });
    }
}

// tst: continent_land, what the seeds' continents have: dry land where the world starts, some more land and some more sea,
//  the next one's land running on from theirs
//  - run: bash bsh/tst.sh continent_land
byte zox_tst_continent_land_ready(ecs* world) {
    (void) world;
    int wet_middles = 0, few = 0;
    float least = 1, most = 0, all = 0;
    lint inside = 0, across = 0;
    for (int seed = 0; seed < zox_tst_continent_seeds; seed++) {
        zox_tst_Continent c, east;
        zox_tst_continent_make(seed, int2_zero, &c);
        zox_tst_continent_make(seed, (int2) { 1, 0 }, &east);
        int land = 0;
        for (int i = 0; i < 32 * 32; i++) {
            const int x = i % 32, y = i / 32;
            wet_middles += x >= 15 && x <= 16 && y >= 15 && y <= 16 && c.land[i] <= continent_sea_level;
            land += east.land[i] > continent_sea_level;
        }
        for (int y = 0; y < 32; y++) {
            across += abs(c.land[31 + y * 32] - east.land[y * 32]);
            inside += abs(c.land[30 + y * 32] - c.land[31 + y * 32]);
        }
        const float share = land / (32 * 32.0f);
        least = float_min(least, share);
        most = float_max(most, share);
        all += share / zox_tst_continent_seeds;
        few += c.count < continent_plates_min || c.count > continent_plates_max;
    }
    zox_log("[tst] continent land shares [%.2f] to [%.2f], [%.2f] on average, steps over a line [%.1f] and by it [%.1f]",
        least, most, all, across / (zox_tst_continent_seeds * 32.0f), inside / (zox_tst_continent_seeds * 32.0f));
    zox_tst_check(!wet_middles, "[%i] cells at a world's middle are under the sea", wet_middles);
    zox_tst_check(all > 0.35f && all < 0.65f && least < 0.2f && most > 0.8f, "land is [%.2f] of them, [%.2f] to [%.2f]",
        all, least, most);
    zox_tst_check(across < inside * 1.2f, "land steps [%.2f] times as much over the line between two",
        across / (float) inside);
    zox_tst_check(!few, "[%i] continents have too few or too many plates", few);
    return 1;
}

// tst: continent_maps, a continent's entity ends with its plates as children and its maps the same as its seed makes
//  - run: bash bsh/tst.sh continent_maps
byte zox_tst_continent_maps_ready(ecs* world) {
    static entity e = 0;
    if (!e) {
        const entity terrain = zox_new();
        zox_setv(terrain, Seed, 666);
        e = spawn_continent(world, prefab_continent, terrain, position_seed2(666, int2_one), int2_one);
        zox_add(e, Generating);
        return 0;
    }
    if (zox_has(e, Generating)) {
        return 0;
    }
    zox_tst_Continent c;
    zox_tst_continent_make(666, int2_one, &c);
    entity plates[continent_plates_max];
    const uint count = zox_get_children_by_id(world, e, plates, continent_plates_max, zox_id(LandPlate));
    zox_tst_check(count == c.count, "it has [%i] plates, not [%i]", count, c.count);
    const LandMap* land = zox_get(e, LandMap);
    const UpliftMap* uplift = zox_get(e, UpliftMap);
    zox_tst_check(made_LandMap(land, continent_map_depth) && made_UpliftMap(uplift, continent_map_depth), "its maps aren't made");
    int off = 0;
    for (int i = 0; i < 32 * 32; i++) {
        const byte2 at = { i % 32, i / 32 };
        off += getv_LandMap(land, continent_map_depth, at) != c.land[i];
        off += getv_UpliftMap(uplift, continent_map_depth, at) != c.uplift[i];
        off += getv_TemperatureMap(zox_get(e, TemperatureMap), continent_map_depth, at) != c.climate[i].x;
        off += getv_HumidityMap(zox_get(e, HumidityMap), continent_map_depth, at) != c.climate[i].y;
    }
    zox_tst_check(!off, "[%i] cells of its maps are another continent's", off);
    return 1;
}

// tool: continent_sheet, 12 seeds' continents, each its land beside its uplift, plates and drifts drawn on that
//  - run: bash bsh/tools/continents.sh
#define zox_tst_sheet_scale 8
static color_rgb zox_tst_land_color(byte land) {
    if (land <= continent_sea_level) {
        const float t = land / (float) continent_sea_level;
        return (color_rgb) { 14 + 30 * t, 34 + 76 * t, 80 + 90 * t };
    }
    const float t = clampf((land - continent_sea_level) / 130.0f, 0, 1);
    return t < 0.5f ? (color_rgb) { 90 + 140 * t, 150 + 30 * t, 74 + 60 * t } :
        (color_rgb) { 160 + 170 * (t - 0.5f), 165 + 160 * (t - 0.5f), 104 + 270 * (t - 0.5f) };
}

static color_rgb zox_tst_uplift_color(byte uplift) {
    const float t = clampf((uplift - continent_uplift_still) / 90.0f, -1, 1);
    return t > 0 ? (color_rgb) { 40 + 210 * t, 40 + 100 * t, 44 } : (color_rgb) { 40, 40 - 90 * t, 44 - 200 * t };
}

// one world's continents side by side, 666's, its middle one in the middle
static void zox_tst_continent_world(ecs* world) {
    (void) world;
    const int scale = 5, columns = 7, rows = 5;
    const int2 size = { columns * 32 * scale, rows * 32 * scale };
    byte* rgb = calloc((size_t) size.x * size.y, 3);
    if (!rgb) {
        return;
    }
    for (int cy = 0; cy < rows; cy++) for (int cx = 0; cx < columns; cx++) {
        zox_tst_Continent c;
        zox_tst_continent_make(666, (int2) { cx - columns / 2, cy - rows / 2 }, &c);
        for (int y = 0; y < 32 * scale; y++) for (int x = 0; x < 32 * scale; x++) {
            const color_rgb colour = zox_tst_land_color(c.land[x / scale + y / scale * 32]);
            byte* pixel = &rgb[((size_t) (cy * 32 * scale + y) * size.x + cx * 32 * scale + x) * 3];
            pixel[0] = colour.r;
            pixel[1] = colour.g;
            pixel[2] = colour.b;
        }
    }
    zox_save_bmp(zox_tst_path("continent_world.bmp"), rgb, size);
    free(rgb);
}

byte zox_tst_continent_sheet_ready(ecs* world) {
    (void) world;
    const int tile = 32 * zox_tst_sheet_scale, gap = 8, columns = 4, rows = 3;
    const int2 size = { columns * (tile * 2 + gap), rows * (tile + gap) };
    byte* rgb = calloc((size_t) size.x * size.y, 3);
    if (!rgb) {
        return 1;
    }
    for (int s = 0; s < columns * rows; s++) {
        zox_tst_Continent c;
        zox_tst_continent_make(666 + s, int2_zero, &c);
        const int2 at = { s % columns * (tile * 2 + gap), s / columns * (tile + gap) };
        for (int y = 0; y < tile; y++) for (int x = 0; x < tile * 2; x++) {
            const int cx = x % tile / zox_tst_sheet_scale, cy = y / zox_tst_sheet_scale, cell = cx + cy * 32;
            color_rgb colour = zox_tst_land_color(c.land[cell]);
            if (x >= tile) {
                colour = zox_tst_uplift_color(c.uplift[cell]);
                const float2 p = { (x - tile) / (float) zox_tst_sheet_scale, y / (float) zox_tst_sheet_scale };
                for (byte i = 0; i < c.count; i++) {
                    float2 q = float2_sub(p, c.plates[i].position);
                    const float along = clampf(q.x * c.plates[i].drift.x + q.y * c.plates[i].drift.y, 0, 100);
                    const float length = c.plates[i].drift.x * c.plates[i].drift.x + c.plates[i].drift.y * c.plates[i].drift.y;
                    const float t = clampf(along / length, 0, 3);
                    const float2 line = { c.plates[i].drift.x * t, c.plates[i].drift.y * t };
                    if (float2_distance(q, line) < 0.15f || float2_distance(p, c.plates[i].position) < 0.5f) {
                        colour = c.plates[i].height > continent_sea_level ? (color_rgb) { 240, 240, 240 } : (color_rgb) { 110, 170, 250 };
                    }
                }
            }
            byte* pixel = &rgb[((size_t) (at.y + y) * size.x + at.x + x) * 3];
            pixel[0] = colour.r;
            pixel[1] = colour.g;
            pixel[2] = colour.b;
        }
    }
    zox_tst_continent_world(world);
    zox_save_bmp(zox_tst_path("continent_sheet.bmp"), rgb, size);
    zox_log("[tst] continent_sheet in [%s]", zox_tst_path("continent_sheet.bmp"));
    free(rgb);
    return 1;
}
