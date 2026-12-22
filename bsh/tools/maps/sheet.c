// Many seeds' dumps on one picture, sheet.png, their numbers as a table under it, sheet.tsv: odd worlds stand out

#define tile_gap 12
#define label_size 18
#define label_lines 2
#define most_sea 60         // %, over it a world is mostly sea
#define most_biome 80       // %, over it a world is nearly one biome

typedef struct {
    const char* seed;
    double sea, biome, median, highest, towns, start, linked, repeats;
    char odd[256];
} World;

// a map by the end of its name: biome is regions_biome too
static int ends_with(const char* text, const char* end) {
    const size_t length = strlen(text), end_length = strlen(end);
    return length >= end_length && !strcmp(text + length - end_length, end);
}

static double sheet_stat(const Stats* stats, const char* group, const char* name) {
    for (int i = 0; i < stats->count; i++) {
        if (ends_with(stats->list[i].group, group) && !strcmp(stats->list[i].name, name)) return stats->list[i].value;
    }
    return 0;
}

static World read_world(const Dump* d) {
    const Stats stats = load_stats(d->folder);
    World w = { .seed = fact(d, "seed") ? fact(d, "seed") : d->folder };
    w.sea = sheet_stat(&stats, "height", "sea");
    w.median = sheet_stat(&stats, "height", "median");
    w.highest = sheet_stat(&stats, "height", "highest");
    for (int i = 0; i < d->keys_count; i++) if (ends_with(d->keys[i].map, "biome")) w.biome = fmax(w.biome, sheet_stat(&stats, "biome", d->keys[i].name));
    w.towns = sheet_stat(&stats, "towns", "a region");
    w.start = sheet_stat(&stats, "towns", "nearest to the start");
    w.linked = sheet_stat(&stats, "roads", "towns on the biggest piece");
    for (int i = 0; i < stats.count; i++) {
        const int repeats = !strncmp(stats.list[i].name, "repeats along", 13);
        if (repeats && stats.list[i].value && (!w.repeats || stats.list[i].value < w.repeats)) w.repeats = stats.list[i].value;
    }
    const int no_town = !sheet_stat(&stats, "towns", "towns") || w.start > fact_int(d, "region", 512);
    snprintf(w.odd, sizeof(w.odd), "%s%s%s%s", w.sea >= most_sea ? "mostly sea, " : "", w.biome >= most_biome ? "one biome, " : "",
        no_town ? "no town near the start, " : "", w.repeats ? "repeats, " : "");
    if (*w.odd) w.odd[strlen(w.odd) - 2] = 0;
    return w;
}

static int sheet_main(const char* out, const char* shown, const char** folders, int count) {
    World* worlds = calloc(count, sizeof(World));
    Canvas sheet = { 0 };
    int2 tile = { 0 };
    int across = 1;
    for (int i = 0; i < count; i++) {
        const Dump d = load_dump(folders[i]);
        const Map* maps[16];
        int maps_count = 0, width = 0, height = 0;
        char names[256];
        snprintf(names, sizeof(names), "%s", shown);
        for (char* name = strtok(names, ","); name && maps_count < 16; name = strtok(NULL, ",")) {
            for (int m = 0; m < d.maps_count; m++) if (ends_with(d.maps[m].name, name)) {
                maps[maps_count++] = &d.maps[m];
                width += d.maps[m].size.x;
                if (d.maps[m].size.y > height) height = d.maps[m].size.y;
                break;
            }
        }
        if (!sheet.rgb) {
            if (!width) {
                fprintf(stderr, "!! no maps [%s] in [%s]\n", shown, folders[i]);
                return 1;
            }
            tile = (int2) { width + tile_gap, height + label_size * label_lines * 5 / 4 + tile_gap * 2 };
            while (across < count && across * tile.x < (count + across - 1) / across * tile.y) across++;
            sheet = make_canvas(across * tile.x + tile_gap, (count + across - 1) / across * tile.y + tile_gap, (color) { 24, 26, 30, 255 });
        }
        World* w = &worlds[i];
        *w = read_world(&d);
        int x = tile_gap + i % across * tile.x;
        const int y = tile_gap + i / across * tile.y;
        char label[256];
        snprintf(label, sizeof(label), "seed %s", w->seed);
        int end = draw_text(&sheet, x, y, label_size, (color) { 255, 255, 255, 255 }, label) + label_size;
        snprintf(label, sizeof(label), "sea %.0f%%  town %.0f away", w->sea, w->start);
        end = draw_text(&sheet, end, y, label_size, (color) { 170, 180, 190, 255 }, label) + label_size;
        draw_text(&sheet, end, y, label_size, (color) { 255, 150, 50, 255 }, w->odd);
        // its biomes in their colours
        const Stats stats = load_stats(d.folder);
        end = x;
        for (int k = 0; k < d.keys_count; k++) if (ends_with(d.keys[k].map, "biome")) {
            const uint c = d.keys[k].c;
            snprintf(label, sizeof(label), "%s %.0f%%", d.keys[k].name, sheet_stat(&stats, "biome", d.keys[k].name));
            end = draw_text(&sheet, end, y + label_size * 5 / 4, label_size, (color) { c >> 16, c >> 8, c, 255 }, label) + label_size;
        }
        for (int m = 0; m < maps_count; m++) {
            draw_map(&sheet, x, y + label_size * label_lines * 5 / 4 + tile_gap / 2, maps[m]);
            x += maps[m]->size.x;
        }
    }
    char path[1024];
    snprintf(path, sizeof(path), "%s/sheet.tsv", out);
    FILE* file = fopen(path, "w");
    if (!file || !save_canvas(&sheet, out, "sheet.png")) return 1;
    fprintf(file, "seed\tsea\tmost_biome\tmedian_height\thighest\ttowns_a_region\ttown_from_start\ttowns_linked\trepeats\todd\n");
    printf("%12s %6s %11s %7s %8s %14s %11s %13s  %s\n", "seed", "sea %", "most biome", "median", "highest", "towns a region", "town from", "towns linked", "odd");
    for (int i = 0; i < count; i++) {
        const World* w = &worlds[i];
        printf("%12s %6.1f %10.1f%% %7.0f %8.0f %14.1f %11.0f %12.1f%%  %s\n", w->seed, w->sea, w->biome, w->median, w->highest, w->towns, w->start, w->linked, w->odd);
        fprintf(file, "%s\t%g\t%g\t%g\t%g\t%g\t%g\t%g\t%g\t%s\n", w->seed, w->sea, w->biome, w->median, w->highest, w->towns, w->start, w->linked, w->repeats, w->odd);
    }
    fclose(file);
    return 0;
}
