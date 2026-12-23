// One picture with everything on it, to look at: a --regions dump's land coloured by its climate and lit from the north
//  west, its seas by their depth, mountains, roads, dungeons (skulls), and towns by their size
//  - heights are the legend's values, climates read back from how far each colour is between its map's two ends
#define atlas_frame 60
#define atlas_dungeon 116       // blocks across, a dungeon that gets its skull
#define atlas_peak 26           // blocks high where rock starts to show

typedef struct { float r, g, b; } Paint;

typedef struct {
    int2 size;
    Paint* paints;
} Atlas;

// colder to warmer down, drier to wetter across
static const Paint atlas_climates[4][3] = {
    { { 226, 228, 226 }, { 236, 241, 245 }, { 240, 246, 250 } },
    { { 168, 164, 132 }, { 128, 150, 112 }, { 86, 126, 100 } },
    { { 206, 188, 122 }, { 140, 170, 86 }, { 66, 126, 66 } },
    { { 230, 200, 134 }, { 196, 182, 92 }, { 48, 118, 58 } },
};
static const Paint atlas_shallow = { 104, 178, 190 }, atlas_mid = { 44, 104, 148 }, atlas_deep = { 18, 48, 92 };
static const Paint atlas_rock = { 128, 116, 104 }, atlas_snow = { 246, 248, 250 }, atlas_ink = { 44, 34, 30 };
static const Paint atlas_road = { 244, 226, 180 }, atlas_paper = { 232, 218, 186 };

static Paint paint_mix(Paint a, Paint b, float t) {
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return (Paint) { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
}

static void atlas_put(Atlas* a, int x, int y, Paint p, float t) {
    if (x < 0 || y < 0 || x >= a->size.x || y >= a->size.y || t <= 0) return;
    Paint* at = &a->paints[(size_t) y * a->size.x + x];
    *at = paint_mix(*at, p, t);
}

static void atlas_disc(Atlas* a, float x, float y, float radius, Paint p, float t) {
    for (int py = y - radius - 1; py <= y + radius + 1; py++) for (int px = x - radius - 1; px <= x + radius + 1; px++) {
        const float inside = radius + 0.5f - hypotf(px - x, py - y);
        atlas_put(a, px, py, p, t * (inside > 1 ? 1 : inside));
    }
}

static void atlas_line(Atlas* a, float x, float y, float x2, float y2, float wide, Paint p, float t) {
    const float length = fmaxf(hypotf(x2 - x, y2 - y), 0.001f);
    for (int py = fminf(y, y2) - wide - 1; py <= fmaxf(y, y2) + wide + 1; py++) {
        for (int px = fminf(x, x2) - wide - 1; px <= fmaxf(x, x2) + wide + 1; px++) {
            const float along = fminf(fmaxf(((px - x) * (x2 - x) + (py - y) * (y2 - y)) / length, 0), length);
            const float off = hypotf(px - x - (x2 - x) * along / length, py - y - (y2 - y) * along / length);
            atlas_put(a, px, py, p, t * fminf(wide / 2 + 0.5f - off, 1));
        }
    }
}

// a peak from the side, its lit half and its shaded one, snow on the higher
static void atlas_mountain(Atlas* a, float x, float y, float size, float cold) {
    for (int py = 0; py <= size; py++) {
        const float half = py * 0.72f;
        for (int px = -half - 1; px <= half + 1; px++) {
            const float edge = fminf(half + 0.5f - fabsf(px), 1), ridge = sinf(py * 0.9f) * size * 0.04f;
            const int snowy = py < size * (0.28f + cold * 0.3f) + sinf(px * 1.7f) * size * 0.06f;
            const Paint face = snowy ? atlas_snow : atlas_rock;
            atlas_put(a, x + px, y - size * 0.6f + py, paint_mix(face, atlas_ink, px > ridge ? 0.42f : snowy ? 0 : 0.05f), edge);
        }
    }
    atlas_line(a, x, y - size * 0.6f, x - size * 0.72f, y + size * 0.4f, 1, atlas_ink, 0.55f);
    atlas_line(a, x, y - size * 0.6f, x + size * 0.72f, y + size * 0.4f, 1, atlas_ink, 0.75f);
}

static void atlas_blur_line(const float* from, float* to, int count, int step, int reach) {
    float sum = 0;
    for (int i = -reach; i <= reach; i++) sum += from[(i < 0 ? 0 : i >= count ? count - 1 : i) * step];
    for (int i = 0; i < count; i++) {
        to[i * step] = sum / (reach * 2 + 1);
        const int in = i + reach + 1, out = i - reach;
        sum += from[(in >= count ? count - 1 : in) * step] - from[(out < 0 ? 0 : out) * step];
    }
}

// a copy smoothed over reach cells, three boxes are near enough round
static float* atlas_blur(const float* values, int side, int reach) {
    const size_t count = (size_t) side * side;
    float* to = malloc(count * sizeof(float));
    float* half = malloc(count * sizeof(float));
    memcpy(to, values, count * sizeof(float));
    for (int pass = 0; pass < 3; pass++) {
        for (int i = 0; i < side; i++) atlas_blur_line(to + (size_t) i * side, half + (size_t) i * side, side, 1, reach);
        for (int i = 0; i < side; i++) atlas_blur_line(half + i, to + i, side, side, reach);
    }
    free(half);
    return to;
}

// a climate map's 0 to 1: its red runs from one end's to the other's (maps_dump_climate_color)
static float* atlas_climate(const Map* map, float low, float high, int reach) {
    const size_t count = (size_t) map->size.x * map->size.y;
    float* values = malloc(count * sizeof(float));
    for (size_t i = 0; i < count; i++) values[i] = ((map->cells[i] >> 16) - low) / (high - low);
    float* smooth = atlas_blur(values, map->size.x, reach);
    free(values);
    return smooth;
}

static Paint atlas_ground(float warm, float wet) {
    const float t = fminf(fmaxf((warm - 0.1f) / 0.8f, 0), 0.999f) * 3, m = fminf(fmaxf((wet - 0.15f) / 0.7f, 0), 0.999f) * 2;
    const int i = t, j = m;
    return paint_mix(paint_mix(atlas_climates[i][j], atlas_climates[i][j + 1], m - j),
        paint_mix(atlas_climates[i + 1][j], atlas_climates[i + 1][j + 1], m - j), t - i);
}

static void atlas_roads(Atlas* a, const char* folder, int low, float scale) {
    static const float wides[] = { 2.8f, 1.2f };
    for (int pass = 0; pass < 2; pass++) {      // all their edges, then all of them over those
        FILE* file = open_table(folder, "along");
        char line[1024];
        int last = -1, last_x = 0, last_z = 0;
        while (file && fgets(line, sizeof(line), file)) {
            int id, along, x, z;
            if (sscanf(line, "%d\t%d\t%d\t%d", &id, &along, &x, &z) != 4) continue;
            if (id == last) {
                atlas_line(a, (last_x - low) / scale, (last_z - low) / scale, (x - low) / scale, (z - low) / scale,
                    wides[pass], pass ? atlas_road : atlas_ink, pass ? 0.6f : 0.12f);
            }
            last = id, last_x = x, last_z = z;
        }
        if (file) fclose(file);
    }
}

// a dungeon: a skull, dark round its edge
static void atlas_skull(Atlas* a, float x, float y, float size) {
    const Paint bone = { 246, 240, 224 };
    for (int pass = 0; pass < 2; pass++) {
        const float edge = pass ? 0 : 1.3f;
        const Paint p = pass ? bone : atlas_ink;
        atlas_disc(a, x, y - size * 0.15f, size * 0.62f + edge, p, 1);
        atlas_line(a, x - size * 0.2f, y + size * 0.55f, x + size * 0.2f, y + size * 0.55f, size * 0.42f + edge * 2, p, 1);
    }
    for (int side = -1; side < 2; side += 2) {
        atlas_disc(a, x + side * size * 0.26f, y - size * 0.08f, size * 0.15f, atlas_ink, 1);
        atlas_line(a, x + side * size * 0.12f, y + size * 0.5f, x + side * size * 0.12f, y + size * 0.72f, 0.6f, atlas_ink, 0.7f);
    }
    atlas_disc(a, x, y + size * 0.2f, size * 0.03f, atlas_ink, 0.9f);
}

// mountains, dungeons, then towns the least first: a city's homes round it, a town's mark, a village's dot
static void atlas_places(Atlas* a, const char* folder, int low, float scale, const float* warm) {
    for (int pass = 0; pass < 4; pass++) {
        FILE* file = open_table(folder, "zones");
        char line[1024], kind[32];
        while (file && fgets(line, sizeof(line), file)) {
            int x, z, size_x, size_z;
            if (sscanf(line, "%*d\t%*d\t%31s\t%d\t%d\t%d\t%d", kind, &x, &z, &size_x, &size_z) != 5) continue;
            const float px = (x - low) / scale, py = (z - low) / scale;
            const int size = size_x > size_z ? size_x : size_z, rank = size >= 128 ? 3 : size >= 96 ? 2 : 1;
            if (px < 0 || py < 0 || px >= a->size.x || py >= a->size.y) continue;
            if (!pass && !strcmp(kind, "mountain")) {
                atlas_mountain(a, px, py, 10 + size / 5.0f, 1 - warm[(size_t) py * a->size.x + (int) px]);
            } else if (!pass && !strcmp(kind, "dungeon") && size >= atlas_dungeon) {
                atlas_skull(a, px, py, 7);
            } else if (pass == rank && !strcmp(kind, "town")) {
                static const float radii[] = { 2.2f, 3.6f, 6.5f };
                static const Paint marks[] = { { 250, 244, 226 }, { 240, 176, 72 }, { 204, 52, 44 } };
                atlas_disc(a, px + 1, py + 1.5f, radii[rank - 1] + 1.4f, atlas_ink, 0.35f);
                atlas_disc(a, px, py, radii[rank - 1] + 1.2f, atlas_ink, 0.9f);
                atlas_disc(a, px, py, radii[rank - 1], marks[rank - 1], 1);
                if (rank == 3) atlas_disc(a, px, py, 2, marks[0], 1);
            }
        }
        if (file) fclose(file);
    }
}

static int atlas_main(const char* folder) {
    const Dump d = load_dump(folder);
    const Map* heights = find_map(&d, "regions_height");
    const Map* temperature = find_map(&d, "regions_temperature");
    const Map* humidity = find_map(&d, "regions_humidity");
    if (!heights || !temperature || !humidity) {
        fprintf(stderr, "!! [%s] isn't a dump of --regions\n", folder);
        return 1;
    }
    const int side = heights->size.x, low = fact_int(&d, "low", 0);
    const float scale = fact_int(&d, "scale", 8), sea = fact_int(&d, "sea", 15) - 0.5f;
    const size_t count = (size_t) side * side;
    float* land = malloc(count * sizeof(float));
    for (size_t i = 0; i < count; i++) land[i] = fmaxf(value_of(&d, "regions_height", heights->cells[i]), 0);
    float* fine = atlas_blur(land, side, 1);
    float* relief = atlas_blur(land, side, 5);
    float* wide = atlas_blur(land, side, 14);
    float* warm = atlas_climate(temperature, 60, 210, 20);
    float* wet = atlas_climate(humidity, 214, 30, 20);
    Atlas a = { { side, side }, malloc(count * sizeof(Paint)) };
    for (int y = 0; y < side; y++) for (int x = 0; x < side; x++) {
        const size_t i = (size_t) y * side + x;
        const int right = x + 1 < side ? 1 : 0, down = y + 1 < side ? side : 0;
        if (fine[i] < sea) {
            const float deep = (sea - wide[i]) / 11;
            Paint p = deep < 0.4f ? paint_mix(atlas_shallow, atlas_mid, deep / 0.4f) : paint_mix(atlas_mid, atlas_deep, (deep - 0.4f) / 0.6f);
            a.paints[i] = paint_mix(p, atlas_shallow, (relief[i] - sea + 3) / 9);
            continue;
        }
        Paint p = atlas_ground(warm[i], wet[i]);
        p = paint_mix(p, atlas_rock, (relief[i] - atlas_peak + 2) / 10);
        // lit from the north west, by the land's broad shape most
        const float slope = (relief[i + right] - relief[i] + relief[i + down] - relief[i]) * 1.5f + (fine[i + right] - fine[i] + fine[i + down] - fine[i]) * 0.06f;
        const float light = fmaxf(fminf(slope, 0.4f), -0.4f);
        p = paint_mix(p, light > 0 ? atlas_snow : atlas_ink, fabsf(light));
        const int coast = (x && fine[i - 1] < sea) || (right && fine[i + 1] < sea) || (y && fine[i - side] < sea) || (down && fine[i + side] < sea);
        a.paints[i] = coast ? paint_mix(p, atlas_ink, 0.3f) : p;
    }
    atlas_roads(&a, folder, low, scale);
    atlas_places(&a, folder, low, scale, warm);
    Canvas canvas = make_canvas(side + atlas_frame * 2, side + atlas_frame * 2, (color) { atlas_paper.r, atlas_paper.g, atlas_paper.b, 255 });
    draw_rect(&canvas, atlas_frame - 14, atlas_frame - 14, side + 28, side + 28, (color) { atlas_ink.r, atlas_ink.g, atlas_ink.b, 255 });
    draw_rect(&canvas, atlas_frame - 10, atlas_frame - 10, side + 20, side + 20, (color) { atlas_paper.r, atlas_paper.g, atlas_paper.b, 255 });
    draw_rect(&canvas, atlas_frame - 3, atlas_frame - 3, side + 6, side + 6, (color) { atlas_ink.r, atlas_ink.g, atlas_ink.b, 255 });
    for (int y = 0; y < side; y++) for (int x = 0; x < side; x++) {
        const Paint p = a.paints[(size_t) y * side + x];
        draw_dot(&canvas, x + atlas_frame, y + atlas_frame, (color) { p.r, p.g, p.b, 255 });
    }
    if (!save_canvas(&canvas, folder, "atlas.png")) return 1;
    printf("%s/atlas.png\n", folder);
    return 0;
}
