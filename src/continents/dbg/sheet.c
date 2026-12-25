// --continent-sheet <folder>: 12 seeds' continents and one world's, drawn as it starts, then quits (bsh/tools/continents.sh)
//  - continent_sheet.bmp: each seed's land, beside it its uplift with its plates and the way each drifts drawn on that
//  - continent_world.bmp: the first seed's 35 round its middle, joined where they join
#define continent_sheet_scale 8

// a continent as its maps are made, a cell a region
typedef struct {
    byte land[32 * 32], uplift[32 * 32];
    byte2 climate[32 * 32];
    ContinentPlate plates[continent_plates_max];
    byte count;
} continent_plan;

static void continent_sheet_plan(uint world_seed, int2 position, continent_plan* c) {
    ContinentPlate plates[continent_plates_near];
    const byte round_count = continent_plates_round(world_seed, position, plates);
    c->count = continent_plates_plan(world_seed, position, c->plates);
    for (int i = 0; i < 32 * 32; i++) {
        continent_land_at(plates, round_count, world_seed, position, (int2) { i % 32, i / 32 }, &c->land[i], &c->uplift[i]);
        c->climate[i] = continent_climate_plan(plates, round_count, world_seed, position, (int2) { i % 32, i / 32 });
    }
}

static inline color_rgb continent_sheet_land(byte land) {
    if (land <= continent_sea_level) {
        const float t = land / (float) continent_sea_level;
        return (color_rgb) { 14 + 30 * t, 34 + 76 * t, 80 + 90 * t };
    }
    const float t = clampf((land - continent_sea_level) / 130.0f, 0, 1);
    return t < 0.5f ? (color_rgb) { 90 + 140 * t, 150 + 30 * t, 74 + 60 * t } :
        (color_rgb) { 160 + 170 * (t - 0.5f), 165 + 160 * (t - 0.5f), 104 + 270 * (t - 0.5f) };
}

static color_rgb continent_sheet_uplift(byte uplift) {
    const float t = clampf((uplift - continent_uplift_still) / 90.0f, -1, 1);
    return t > 0 ? (color_rgb) { 40 + 210 * t, 40 + 100 * t, 44 } : (color_rgb) { 40, 40 - 90 * t, 44 - 200 * t };
}

// a picture into the folder
static inline void continent_sheet_save(const char* folder, const char* name, const byte* rgb, int2 size) {
    char path[300];
    snprintf(path, sizeof(path), "%s/%s.bmp", folder, name);
    if (!zox_save_bmp(path, rgb, size)) {
        zox_loge("couldn't write [%s]", path);
    }
}

// one world's continents side by side, its middle one in the middle
static void continent_sheet_world(const char* folder, uint seed) {
    const int scale = 5, columns = 7, rows = 5;
    const int2 size = { columns * 32 * scale, rows * 32 * scale };
    byte* rgb = calloc((size_t) size.x * size.y, 3);
    if (!rgb) {
        return;
    }
    for (int cy = 0; cy < rows; cy++) for (int cx = 0; cx < columns; cx++) {
        continent_plan c;
        continent_sheet_plan(seed, (int2) { cx - columns / 2, cy - rows / 2 }, &c);
        for (int y = 0; y < 32 * scale; y++) for (int x = 0; x < 32 * scale; x++) {
            const color_rgb colour = continent_sheet_land(c.land[x / scale + y / scale * 32]);
            byte* pixel = &rgb[((size_t) (cy * 32 * scale + y) * size.x + cx * 32 * scale + x) * 3];
            pixel[0] = colour.r;
            pixel[1] = colour.g;
            pixel[2] = colour.b;
        }
    }
    continent_sheet_save(folder, "continent_world", rgb, size);
    free(rgb);
}

static void continent_sheet_seeds(const char* folder, uint seed) {
    const int tile = 32 * continent_sheet_scale, gap = 8, columns = 4, rows = 3;
    const int2 size = { columns * (tile * 2 + gap), rows * (tile + gap) };
    byte* rgb = calloc((size_t) size.x * size.y, 3);
    if (!rgb) {
        return;
    }
    for (int s = 0; s < columns * rows; s++) {
        continent_plan c;
        continent_sheet_plan(seed + s, int2_zero, &c);
        const int2 at = { s % columns * (tile * 2 + gap), s / columns * (tile + gap) };
        for (int y = 0; y < tile; y++) for (int x = 0; x < tile * 2; x++) {
            const int cx = x % tile / continent_sheet_scale, cy = y / continent_sheet_scale, cell = cx + cy * 32;
            color_rgb colour = continent_sheet_land(c.land[cell]);
            if (x >= tile) {
                colour = continent_sheet_uplift(c.uplift[cell]);
                const float2 p = { (x - tile) / (float) continent_sheet_scale, y / (float) continent_sheet_scale };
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
    continent_sheet_save(folder, "continent_sheet", rgb, size);
    free(rgb);
}

static void process_launch_continent_sheet(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "continents"), argv)) {
            const char* seed = getenv("zox_tst_seed");
            const uint first = seed ? strtoul(seed, NULL, 10) : 666;
            continent_sheet_seeds(argv[2], first);
            continent_sheet_world(argv[2], first);
            engine_end();
        }
    }
}

static void spawn_continent_sheet(ecs* world) {
    static const char* launch_args[] = { "--continent-sheet" };
    spawn_launch_args(world, zox_lookup(world, "continents"), launch_args, 1);
    zox_on_add(process_launch_continent_sheet, [none] args.ArgInvoke);
}
