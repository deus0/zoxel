// A line through the land from the side, slice.png: what its chunks held (the tables: src/towns/dbg/maps_slice.c)
//  - blocks in their own colours, roads orange, caves dark, a zone's rooms (a dungeon) violet, dug out of the land bluer, a
//    white line where the land was before anything was built on it
//  - what's along it is named over it and listed: towns, water, caves, zones, roads, and where a road is a bridge (open
//    under it) or a tunnel (blocks over it)

#define town_highway 9          // src/towns/com/types.c
#define slice_width 1800        // pixels, about
#define label_gap 6             // columns apart, two stretches of the same are one

typedef struct { int from, to, block; char kind[32]; } Run;
typedef struct { int x, z, ground, water, map, first, count; } Column;

typedef struct {
    Column* columns;
    Run* runs;
    int count, runs_count;
    Dump dump;
} Slice;

static const Key* slice_block(const Slice* s, int block) {
    for (int i = 0; i < s->dump.keys_count; i++) {
        if (s->dump.keys[i].value == block && !strcmp(s->dump.keys[i].map, "slice")) return &s->dump.keys[i];
    }
    return NULL;
}

static const Run* slice_run(const Slice* s, int i, int y) {
    const Column* c = &s->columns[i];
    for (int k = c->first; k < c->first + c->count; k++) if (y >= s->runs[k].from && y <= s->runs[k].to) return &s->runs[k];
    return NULL;
}

static int is_block(const Slice* s, const Run* run, const char* name) {
    const Key* key = run && run->block ? slice_block(s, run->block) : NULL;
    return key && !strncmp(key->name, name, strlen(name));
}

static color slice_color_at(const void* land, int i, int y) {
    const Slice* s = land;
    const Run* run = slice_run(s, i, y);
    const int ground = s->columns[i].ground;
    if (!run || !strcmp(run->kind, "missing")) return (color) { 255, 0, 255, 255 };
    if (run->block) {
        const Key* key = slice_block(s, run->block);
        const color c = !key ? (color) { 0 } : is_block(s, run, "road") ? (color) { 235, 120, 20, 255 } : (color) { key->c >> 16, key->c >> 8, key->c, 255 };
        return c;
    }
    if (!strcmp(run->kind, "cave")) return (color) { 45, 32, 28, 255 };
    if (y <= ground && !strcmp(run->kind, "sky")) return (color) { 140, 175, 215, 255 };
    if (y <= ground && strcmp(run->kind, "open")) return (color) { 150, 90, 190, 255 };
    return !strcmp(run->kind, "sky") ? (color) { 205, 222, 236, 255 } : (color) { 180, 196, 210, 255 };
}

// is there one of these along at a column
static int slice_has(const Slice* s, int i, const char* what) {
    const Column* c = &s->columns[i];
    if (!strcmp(what, "town")) return c->map && c->map != town_highway;
    int deck = -1;
    for (int k = c->first; k < c->first + c->count; k++) {
        const Run* run = &s->runs[k];
        if (!strcmp(what, "water") && is_block(s, run, "water")) return 1;
        if (!run->block && run->from <= c->ground && !strcmp(run->kind, what)) return 1;
        if (c->map == town_highway && is_block(s, run, "road")) deck = k;
    }
    if (deck < 0) return 0;
    const int bridge = deck > c->first && (!s->runs[deck - 1].block || is_block(s, &s->runs[deck - 1], "water"));
    int tunnel = 0;
    for (int k = deck + 1; k < c->first + c->count; k++) tunnel |= s->runs[k].block > 0;
    return !strcmp(what, "bridge") ? bridge : !strcmp(what, "tunnel") ? tunnel && !bridge : !strcmp(what, "road") && !bridge && !tunnel;
}

static int read_slice(const char* folder, Slice* s) {
    char line[1024];
    s->dump = load_dump(folder);
    FILE* file = open_table(folder, "slice"), *runs = open_table(folder, "slice_runs");
    if (!file || !runs) return 0;
    for (Column c = { 0 }; fgets(line, sizeof(line), file);) {
        if (sscanf(line, "%*d\t%d\t%d\t%d\t%d\t%d", &c.x, &c.z, &c.ground, &c.water, &c.map) == 5) *added(s->columns, s->count) = c;
    }
    int along;
    for (Run r; fgets(line, sizeof(line), runs);) {
        if (sscanf(line, "%d\t%d\t%d\t%31[^\t]\t%d", &along, &r.from, &r.to, r.kind, &r.block) != 5 || along >= s->count) continue;
        if (!s->columns[along].count++) s->columns[along].first = s->runs_count;
        *added(s->runs, s->runs_count) = r;
    }
    fclose(file);
    fclose(runs);
    return s->count > 0;
}

// the stretches of what's along it, named over the picture in rows that don't overlap; returns the rows it needs. With no
//  canvas it only finds those
static int draw_stretches(Canvas* canvas, const Side* side, const Slice* s) {
    // in the order they matter most
    const char* known[] = { "town", "road", "bridge", "tunnel", "dungeon", "cave", "water" };
    const color white = { 255, 255, 255, 255 };
    int* row_ends = calloc(s->count * sizeof(known) / sizeof(known[0]) + 1, sizeof(int));
    int rows = 0;
    for (int n = 0; n < (int) (sizeof(known) / sizeof(known[0])); n++) for (int i = 0; i < s->count; i++) {
        const char* what = known[n];
        if (!slice_has(s, i, what)) continue;
        int end = i, row = 0;
        for (int k = i; k < s->count && k <= end + label_gap; k++) if (slice_has(s, k, what)) end = k;
        const int x = side_left + i * side->pixels, width = (end - i + 1) * side->pixels, words = strlen(what) * side_text;
        while (row_ends[row] > x) row++;
        if (row >= rows) rows = row + 1;
        row_ends[row] = x + (width > words ? width : words);
        if (canvas) {
            const int y = side_top + row * side_text * 3 / 2;
            printf("  %-8s %5d to %5d  [%d %d] to [%d %d]\n", what, i, end, s->columns[i].x, s->columns[i].z, s->columns[end].x, s->columns[end].z);
            draw_text(canvas, x + 3, y, side_text, white, what);
            draw_rect(canvas, x, y + side_text + 2, width, 2, white);
            draw_rect(canvas, x, y, 1, side_text + 4, white);
        }
        i = end;
    }
    free(row_ends);
    return rows;
}

static int slice_main(const char* folder) {
    Slice s = { 0 };
    if (!read_slice(folder, &s)) {
        fprintf(stderr, "!! no slice in [%s], run bash bsh/tool.sh maps --slice x,z,x,z first\n", folder);
        return 1;
    }
    // from under its lowest opening, or the world's bottom, to over its highest block
    int low = s.columns[0].ground, high = low, bottom = low;
    for (int i = 0; i < s.runs_count; i++) {
        const Run* run = &s.runs[i];
        if (!run->block && run->from < low) low = run->from;
        if (run->block && run->to > high) high = run->to;
        if (run->from < bottom) bottom = run->from;
    }
    const int pixels = slice_width / s.count;
    Side side = { .count = s.count, .low = low - 8 < bottom ? bottom : low - 8, .high = high + 6, .pixels = pixels < 2 ? 2 : pixels > 8 ? 8 : pixels,
        .step_blocks = 1 };
    side.rows = draw_stretches(NULL, &side, &s);
    const Column* first = &s.columns[0];
    const Column* last = &s.columns[s.count - 1];
    char title[512];
    snprintf(title, sizeof(title), "seed %s from %d %d to %d %d", fact(&s.dump, "seed"), first->x, first->z, last->x, last->z);
    printf("%s, heights [%d to %d]\n", title, side.low, side.high);
    Canvas canvas = draw_side_view(&side, title, slice_color_at, &s);
    for (int i = 0; i < s.count; i++) draw_rect(&canvas, side_left + i * side.pixels, side_y(&side, s.columns[i].ground), side.pixels, 1, (color) { 255, 255, 255, 255 });
    draw_stretches(&canvas, &side, &s);
    const int saved = save_canvas(&canvas, folder, "slice.png");
    if (saved) printf("%s/slice.png\n", folder);
    free(canvas.rgb);
    return !saved;
}
