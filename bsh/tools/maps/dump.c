// A maps dump's files, whatever is in its folder (written by src/towns/dbg): its maps by name (<map>.bmp), what their
//  colours mean (legend.tsv), its facts (dump.tsv) and the numbers worked out of it (stats.tsv)
#include <dirent.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// the engine's own pictures
typedef uint8_t byte;
typedef unsigned int uint;
typedef struct { byte r, g, b, a; } color;
typedef struct { int x, y; } int2;
#include "../../../src/graphics/fun/png.c"
#include "../../../src/graphics/fun/bmp.c"

#define colors_count (1 << 24)
#define name_size 256

typedef struct {
    char name[name_size];
    int2 size;
    uint* cells;        // a colour each, 0xrrggbb
} Map;

// a colour in a map: its value and name
typedef struct {
    char map[name_size], name[name_size];
    int value;
    uint c;
} Key;

typedef struct {
    char name[name_size], value[256];
} Fact;

typedef struct {
    const char* folder;
    Map* maps;
    Key* keys;
    Fact* facts;
    int maps_count, keys_count, facts_count;
} Dump;

typedef struct {
    char group[name_size], name[name_size], unit[16];
    double value;
} Stat;

typedef struct {
    Stat* list;
    int count;
} Stats;

// one more of a growing list, zeroed
#define added(list, count) (list = realloc(list, sizeof(*list) * (count + 1)), memset(&list[count], 0, sizeof(*list)), &list[count++])

// a table of a folder, past its header, NULL if it isn't there
static FILE* open_table(const char* folder, const char* name) {
    char path[1024], line[1024];
    snprintf(path, sizeof(path), "%s/%s.tsv", folder, name);
    FILE* file = fopen(path, "r");
    if (file && !fgets(line, sizeof(line), file)) {
        fclose(file);
        file = NULL;
    }
    return file;
}

static const char* fact(const Dump* d, const char* name) {
    for (int i = 0; i < d->facts_count; i++) if (!strcmp(d->facts[i].name, name)) return d->facts[i].value;
    return NULL;
}

static int fact_int(const Dump* d, const char* name, int none_value) {
    const char* value = fact(d, name);
    return value ? atoi(value) : none_value;
}

// a map that isn't the land: a drawing, lods
static int is_aside(const Dump* d, const char* map) {
    const char* aside = fact(d, "aside");
    return aside && strstr(aside, map) != NULL;
}

// one of the dump's own maps: its folder may hold an older one's (a dump that lists none: all there)
static int is_listed(const Dump* d, const char* map) {
    int listed = 0;
    for (int i = 0; i < d->facts_count; i++) if (!strcmp(d->facts[i].name, "map")) {
        if (!strcmp(d->facts[i].value, map)) return 1;
        listed = 1;
    }
    return !listed;
}

static int brightness(uint c) {
    return ((c >> 16) + (c >> 8 & 255) + (c & 255)) / 3;
}

static Map load_map(const char* folder, const char* name) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s.bmp", folder, name);
    Map map = { 0 };
    byte* rgb = zox_load_bmp(path, &map.size);
    if (!rgb) return map;
    snprintf(map.name, sizeof(map.name), "%s", name);
    const size_t count = (size_t) map.size.x * map.size.y;
    map.cells = malloc(sizeof(uint) * count);
    for (size_t i = 0; i < count; i++) map.cells[i] = rgb[i * 3] << 16 | rgb[i * 3 + 1] << 8 | rgb[i * 3 + 2];
    free(rgb);
    return map;
}

static int compare_maps(const void* a, const void* b) {
    return strcmp(((const Map*) a)->name, ((const Map*) b)->name);
}

static Dump load_dump(const char* folder) {
    Dump d = { .folder = folder };
    char line[1024];
    FILE* file = open_table(folder, "dump");
    while (file && fgets(line, sizeof(line), file)) {
        Fact f = { 0 };
        if (sscanf(line, "%255[^\t]\t%255[^\n]", f.name, f.value) == 2) *added(d.facts, d.facts_count) = f;
    }
    if (file) fclose(file);
    file = open_table(folder, "legend");
    while (file && fgets(line, sizeof(line), file)) {
        Key key = { 0 };
        int r, g, b;
        if (sscanf(line, "%255[^\t]\t%d\t%255[^\t]\t%d\t%d\t%d", key.map, &key.value, key.name, &r, &g, &b) == 6) {
            key.c = r << 16 | g << 8 | b;
            *added(d.keys, d.keys_count) = key;
        }
    }
    if (file) fclose(file);
    DIR* directory = opendir(folder);
    if (!directory) {
        fprintf(stderr, "!! no folder [%s]\n", folder);
        exit(1);
    }
    for (struct dirent* entry; (entry = readdir(directory));) {
        char* end = strrchr(entry->d_name, '.');
        if (!end || strcmp(end, ".bmp")) continue;
        *end = 0;
        const Map map = is_listed(&d, entry->d_name) ? load_map(folder, entry->d_name) : (Map) { 0 };
        if (map.cells) *added(d.maps, d.maps_count) = map;
    }
    closedir(directory);
    if (d.maps_count) qsort(d.maps, d.maps_count, sizeof(Map), compare_maps);
    return d;
}

static void add_stat(Stats* stats, const char* group, const char* name, double value, const char* unit) {
    Stat* s = added(stats->list, stats->count);
    snprintf(s->group, sizeof(s->group), "%s", group);
    snprintf(s->name, sizeof(s->name), "%s", name);
    snprintf(s->unit, sizeof(s->unit), "%s", unit);
    s->value = value;
}

static const Stat* find_stat(const Stats* stats, const char* group, const char* name) {
    for (int i = 0; i < stats->count; i++) {
        if (!strcmp(stats->list[i].group, group) && !strcmp(stats->list[i].name, name)) return &stats->list[i];
    }
    return NULL;
}

static int find_group(const Stats* stats, const char* group) {
    for (int i = 0; i < stats->count; i++) if (!strcmp(stats->list[i].group, group)) return 1;
    return 0;
}

static Stats load_stats(const char* folder) {
    Stats stats = { 0 };
    char line[1024];
    FILE* file = open_table(folder, "stats");
    while (file && fgets(line, sizeof(line), file)) {
        Stat s = { 0 };
        if (sscanf(line, "%255[^\t]\t%255[^\t]\t%lf\t%15[^\n]", s.group, s.name, &s.value, s.unit) >= 3) *added(stats.list, stats.count) = s;
    }
    if (file) fclose(file);
    return stats;
}

static void save_stats(const char* folder, const Stats* stats) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/stats.tsv", folder);
    FILE* file = fopen(path, "w");
    if (!file) {
        fprintf(stderr, "!! couldn't write [%s]\n", path);
        exit(1);
    }
    fprintf(file, "group\tname\tvalue\tunit\n");
    for (int i = 0; i < stats->count; i++) {
        const Stat* s = &stats->list[i];
        fprintf(file, "%s\t%s\t%g\t%s\n", s->group, s->name, s->value, s->unit);
    }
    fclose(file);
}

// a value as it reads best: whole when it's big or whole, else a decimal
static const char* stat_text(char* text, int size, double value, const char* unit) {
    snprintf(text, size, fabs(value) >= 100 || value == floor(value) ? "%.0f%s%s" : "%.1f%s%s", value, *unit && *unit != '%' ? " " : "", unit);
    return text;
}
