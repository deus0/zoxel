// What the land of a dump is, as numbers: each map's shares, values and patches, whether it repeats, the towns and roads

#define bands_most 16           // of values in a histogram
#define names_most 32           // a map with no legend and more colours than this is read by its brightness
#define repeats_from 0.9f       // how alike a map is with itself moved, 0 by chance and 1 all of it, to say it repeats
#define repeats_past 0.1f       // it is first moved until this little alike: land is like the land beside it
#define repeats_lines 256       // of a map compared to find a shift, all of them to check it
#define overlap_least 8         // of its side, the least a map moved must still cover

static uint* color_counts;      // how many cells of each colour, the map being read

static int compare_floats(const void* a, const void* b) {
    const float x = *(const float*) a, y = *(const float*) b;
    return x < y ? -1 : x > y;
}

static float median(float* values, int count) {
    qsort(values, count, sizeof(float), compare_floats);
    return count ? values[count / 2] : 0;
}

// how alike cells are with those shift along their lines: the share that's the same, over what chance gives
static float alike_at(const uint* cells, int length, int lines, int each, int shift, float chance) {
    long same = 0, all = 0;
    for (int y = 0; y < lines; y += each) {
        const uint* line = &cells[(size_t) y * length];
        uint count = 0;
        for (int x = 0; x < length - shift; x++) count += line[x] == line[x + shift];
        same += count;
        all += length - shift;
    }
    return ((float) same / all - chance) / (1 - chance);
}

// the first shift a map lines up with itself again at, 0 none; how alike it is there, else at the likest
static int find_repeat(const uint* cells, int length, int lines, float chance, float* alike, int* likest) {
    const int each = lines / repeats_lines + 1, most = length - length / overlap_least;
    int shift = 1, found = 0;
    *alike = *likest = 0;
    while (shift < most && alike_at(cells, length, lines, each, shift, chance) >= repeats_past) shift++;
    for (float best = 0; shift < most; shift++) {
        const float a = alike_at(cells, length, lines, each, shift, chance);
        if (found && a <= best) break;      // past the top of where it lines up
        if (a > best) {
            best = a;
            *likest = shift;
            found |= a >= repeats_from;
        }
    }
    if (*likest) *alike = alike_at(cells, length, lines, 1, *likest, chance);
    return found ? *likest : 0;
}

static void repeat_stats(Stats* stats, const Map* map, int scale, const char* unit) {
    const int2 size = map->size;
    const size_t count = (size_t) size.x * size.y;
    double chance = 0;
    for (size_t i = 0; i < count; i++) chance += color_counts[map->cells[i]] / (double) count;
    chance /= count;
    if (chance > 0.999) return;     // one colour everywhere
    uint* turned = malloc(sizeof(uint) * count);
    for (int y = 0; y < size.y; y++) for (int x = 0; x < size.x; x++) turned[(size_t) x * size.y + y] = map->cells[(size_t) y * size.x + x];
    for (int axis = 0; axis < 2; axis++) {
        float alike;
        int likest;
        const int length = axis ? size.y : size.x;
        const int shift = find_repeat(axis ? turned : map->cells, length, axis ? size.x : size.y, chance, &alike, &likest);
        char name[name_size];
        snprintf(name, sizeof(name), "repeats along %c", axis ? 'z' : 'x');
        add_stat(stats, map->name, name, shift * scale, unit);
        if (shift) printf("  !! %s repeats every %d %s along %c (%.1f%% alike)\n", map->name, shift * scale, unit, axis ? 'z' : 'x', alike * 100);
        else if (!likest) printf("  %s is alike all along %c\n", map->name, axis ? 'z' : 'x');
        else printf("  %s doesn't repeat along %c (likest moved %d %s, %.1f%% alike)\n", map->name, axis ? 'z' : 'x', likest * scale, unit, alike * 100);
    }
    free(turned);
}

// patches of one colour, joined side to side: how far across they are, how far a walk is before it changes
static void patch_stats(Stats* stats, const Map* map, int scale, const char* unit) {
    const int2 size = map->size;
    const int count = size.x * size.y;
    int* waiting = malloc(sizeof(int) * count);
    byte* seen = calloc(count, 1);
    float* across = malloc(sizeof(float) * count);
    int patches = 0, biggest = 0, filled = 0;
    long changes = 0;
    for (int i = 0; i < count; i++) {
        const int x = i % size.x, y = i / size.x;
        changes += (x && map->cells[i] != map->cells[i - 1]) + (y && map->cells[i] != map->cells[i - size.x]);
        if (seen[i]) continue;
        int area = 0, left = 0;
        waiting[left++] = i;
        seen[i] = 1;
        while (left) {
            const int at = waiting[--left], ax = at % size.x;
            const int beside[4] = { ax ? at - 1 : -1, ax + 1 < size.x ? at + 1 : -1, at - size.x, at + size.x < count ? at + size.x : -1 };
            area++;
            for (int k = 0; k < 4; k++) if (beside[k] >= 0 && !seen[beside[k]] && map->cells[beside[k]] == map->cells[i]) {
                seen[beside[k]] = 1;
                waiting[left++] = beside[k];
            }
        }
        // a cell of ground each, so the median is what a place is in, not the many specks
        for (int k = 0; k < area; k++) across[filled++] = sqrtf(area);
        patches++;
        if (area > biggest) biggest = area;
    }
    add_stat(stats, map->name, "patches", patches, "");
    add_stat(stats, map->name, "patch across, median", median(across, count) * scale, unit);
    add_stat(stats, map->name, "biggest patch", biggest * 100.0 / count, "%");
    add_stat(stats, map->name, "walk till it changes", 2.0 * count / (changes + size.x + size.y) * scale, unit);
    free(waiting);
    free(seen);
    free(across);
}

typedef struct { int value, count; } Counted;

static int compare_counted(const void* a, const void* b) {
    return ((const Counted*) a)->value - ((const Counted*) b)->value;
}

// a map's values in even bands, and where its lowest, middle and highest are
static void value_stats(Stats* stats, const char* map, Counted* values, int count, int top, long cells) {
    int band = 1;
    while ((top + 1) / band > bands_most) band *= 2;
    qsort(values, count, sizeof(Counted), compare_counted);
    long passed = 0;
    int middle = 0;
    for (int i = 0; i < count; i++) {
        if (passed <= cells / 2) middle = values[i].value;
        passed += values[i].count;
    }
    add_stat(stats, map, "lowest", count ? values[0].value : 0, "");
    add_stat(stats, map, "median", middle, "");
    add_stat(stats, map, "highest", count ? values[count - 1].value : 0, "");
    for (int low = 0, i = 0; low <= top; low += band) {
        long in = 0;
        for (; i < count && values[i].value < low + band; i++) in += values[i].count;
        char name[name_size];
        snprintf(name, sizeof(name), "%d to %d", low, low + band - 1);
        if (in) add_stat(stats, map, name, in * 100.0 / cells, "%");
    }
}

static void map_stats(const Dump* d, const Map* map, Stats* stats) {
    const long cells = (long) map->size.x * map->size.y;
    int colors = 0, top = 0, keyed = 0;
    for (int c = 0; c < colors_count; c++) colors += color_counts[c] > 0;
    Counted* values = calloc(d->keys_count + 256, sizeof(Counted));
    int count = 0, ramp = 0;
    Stats shares = { 0 };
    // by its legend: a share a name; a name of many values has a histogram of them too
    for (int k = 0; k < d->keys_count; k++) {
        const Key* key = &d->keys[k];
        if (strcmp(key->map, map->name)) continue;
        keyed++;
        if (key->value > top) top = key->value;
        Stat* share = (Stat*) find_stat(&shares, map->name, key->name);
        if (share) ramp = 1;
        else add_stat(&shares, map->name, key->name, 0, "%"), share = &shares.list[shares.count - 1];
        // two values of one colour: the first has it
        for (int j = k - 1; j >= 0 && color_counts[key->c]; j--) if (!strcmp(d->keys[j].map, map->name) && d->keys[j].c == key->c) goto next;
        if (color_counts[key->c]) values[count++] = (Counted) { key->value, color_counts[key->c] };
        share->value += color_counts[key->c] * 100.0 / cells;
        next:;
    }
    if (!keyed && colors <= names_most) {
        for (int c = 0; c < colors_count; c++) if (color_counts[c]) {
            char name[name_size];
            snprintf(name, sizeof(name), "#%06x", c);
            add_stat(&shares, map->name, name, color_counts[c] * 100.0 / cells, "%");
        }
    } else if (!keyed) {
        for (int c = 0; c < colors_count; c++) if (color_counts[c]) {
            const int bright = brightness(c);
            values[bright].value = bright;
            values[bright].count += color_counts[c];
        }
        for (int v = 0; v < 256; v++) if (values[v].count) values[count++] = values[v];
        ramp = 1, top = 255;
        printf("  %s: no legend, by its brightness\n", map->name);
    }
    for (int i = 0; i < shares.count; i++) add_stat(stats, map->name, shares.list[i].name, shares.list[i].value, "%");
    if (ramp) value_stats(stats, map->name, values, count, top, cells);
    else patch_stats(stats, map, fact_int(d, "scale", 1), fact(d, "scale") ? "blocks" : "pixels");
    free(shares.list);
    free(values);
}

static void town_stats(const Dump* d, Stats* stats) {
    FILE* file = open_table(d->folder, "zones");
    if (!file) return;
    char line[1024], kind[name_size];
    int2* towns = NULL;
    int count = 0;
    for (int2 at; fgets(line, sizeof(line), file);) {
        if (sscanf(line, "%*d\t%*d\t%255[^\t]\t%d\t%d", kind, &at.x, &at.y) == 3 && !strcmp(kind, "town")) *added(towns, count) = at;
    }
    fclose(file);
    float* nearest = malloc(sizeof(float) * (count + 1));
    float start = INFINITY;
    const int2 from = { fact_int(d, "start_x", 0), fact_int(d, "start_z", 0) };
    for (int i = 0; i < count; i++) {
        nearest[i] = INFINITY;
        for (int j = 0; j < count; j++) if (j != i) nearest[i] = fminf(nearest[i], hypotf(towns[i].x - towns[j].x, towns[i].y - towns[j].y));
        start = fminf(start, hypotf(towns[i].x - from.x, towns[i].y - from.y));
    }
    add_stat(stats, "towns", "towns", count, "");
    const int region = fact_int(d, "region", 0);
    if (region && d->maps_count) {
        const double side = d->maps[0].size.x * (double) fact_int(d, "scale", 1) / region;
        add_stat(stats, "towns", "a region", count / (side * side), "");
    }
    if (count) add_stat(stats, "towns", "nearest to the start", start, "blocks");
    if (count > 1) {
        add_stat(stats, "towns", "to the nearest other, median", median(nearest, count), "blocks");
        add_stat(stats, "towns", "to the nearest other, least", nearest[0], "blocks");
        add_stat(stats, "towns", "to the nearest other, most", nearest[count - 1], "blocks");
    }
    free(towns);
    free(nearest);
}

// what each step of generation cost (src/towns/dbg/maps_cost.c): in all and for each of what it makes, and how many were
//  made at each lod
static void cost_stats(const char* folder, Stats* stats) {
    char line[1024], kind[64], step[64], name[name_size];
    Stats made = { 0 };
    double value;
    int lod;
    FILE* file = open_table(folder, "made");
    while (file && fgets(line, sizeof(line), file)) {
        if (sscanf(line, "%63s\t%d\t%lf", kind, &lod, &value) != 3) continue;
        const Stat* total = find_stat(&made, "", kind);
        if (total) made.list[total - made.list].value += value;
        else add_stat(&made, "", kind, value, "");
        if (strcmp(kind, "regions")) {
            snprintf(name, sizeof(name), "%s at lod %d", kind, lod);
            add_stat(stats, "made", name, value, "");
        }
    }
    if (file) fclose(file);
    for (int i = 0; i < made.count; i++) add_stat(stats, "made", made.list[i].name, made.list[i].value, "");
    for (int each = 0; each < 2; each++) {
        file = open_table(folder, "cost");
        while (file && fgets(line, sizeof(line), file)) {
            if (sscanf(line, "%63s\t%63s\t%lf", kind, step, &value) != 3) continue;
            const Stat* total = find_stat(&made, "", kind);
            if (each && !total) continue;
            snprintf(name, sizeof(name), "%s %s", kind, step);
            add_stat(stats, each ? "cost each" : "cost", name, each ? value * 1000 / total->value : value, each ? "us" : "ms");
        }
        if (file) fclose(file);
    }
}

// a group a heading, its shares with bars
static void print_stats(const Stats* stats) {
    const char* group = "";
    for (int i = 0; i < stats->count; i++) {
        const Stat* s = &stats->list[i];
        char text[64];
        if (!strncmp(s->name, "repeats along", 13)) continue;     // said as found
        if (strcmp(s->group, group)) printf("%s\n", group = s->group);
        printf("  %-30s %12s", s->name, stat_text(text, sizeof(text), s->value, s->unit));
        if (*s->unit == '%') {
            printf("  ");
            for (int k = 1; k <= s->value / 2 + 0.5; k++) putchar('#');
        }
        putchar('\n');
    }
}

static int stats_main(const char* folder) {
    const Dump d = load_dump(folder);
    Stats stats = { 0 };
    const int scale = fact_int(&d, "scale", 1);
    const char* unit = fact(&d, "scale") ? "blocks" : "pixels";
    printf("[%s]", folder);
    for (int i = 0; i < d.facts_count; i++) if (strcmp(d.facts[i].name, "aside") && strcmp(d.facts[i].name, "map")) printf(" %s %s", d.facts[i].name, d.facts[i].value);
    printf("\nrepeats\n");
    color_counts = calloc(colors_count, sizeof(uint));
    for (int m = 0; m < d.maps_count; m++) {
        const Map* map = &d.maps[m];
        if (is_aside(&d, map->name)) continue;
        memset(color_counts, 0, sizeof(uint) * colors_count);
        for (size_t i = 0; i < (size_t) map->size.x * map->size.y; i++) color_counts[map->cells[i]]++;
        map_stats(&d, map, &stats);
        repeat_stats(&stats, map, scale, unit);
    }
    town_stats(&d, &stats);
    road_stats(folder, &stats);
    cost_stats(folder, &stats);
    print_stats(&stats);
    save_stats(folder, &stats);
    return 0;
}
