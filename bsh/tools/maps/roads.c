// The roads of a dump summed up, and drawn from the side (the tables: src/towns/dbg/maps_plan.c)
//  - roads <folder>: the roads as a whole: how much is dammed, filled and cut, roads over tunnels, steps, and how
//    many pieces they're in (a town off the biggest can't be walked to by road); --roads: a line a road too
//  - roads <folder> --worst <n>: side views of the n roads whose decks are farthest off their ground, or
//    --road <id>: side_<id>.png, side_scale pixels a step, a line every 8 blocks up, darkest at 0

#define side_scale 5
#define near_blocks 3       // roads this close join
#define off_ground 2        // a deck farther than this over or under its ground is filled or cut
#define map_highway 9       // src/towns/com/types.c
#define headroom 4          // drawn open over a deck bored through ground
#define none (-1000)

typedef struct { int road, along, x, z, ground, water, deck, drawn, map, lod, roof, floor; } Step;
typedef struct {
    int id, x, z, end_x, end_z;
    char kind[16], state[16];
    int first, count;                   // its steps
    int wet, dam, fill, cut, filled, cuts, over, mouth, step;
    int bridge, open, tunnel, bored;    // over water or a dip, open under it; deep under the land, roofed
    long off;                           // how far its deck is off its ground, summed
} Road;

static Step* steps;
static Road* roads;
static int steps_count, roads_count, step_blocks = 1;     // blocks from a step to the next
static int* pieces;     // a road's piece, by union

static int piece_of(int i) {
    while (pieces[i] != i) i = pieces[i] = pieces[pieces[i]];
    return i;
}

static int compare_places(const void* a, const void* b) {
    const Step* s = *(Step* const*) a;
    const Step* t = *(Step* const*) b;
    return s->x != t->x ? s->x - t->x : s->z - t->z;
}

static int read_tables(const char* folder) {
    char line[1024];
    FILE* file = open_table(folder, "highways"), *walked = open_table(folder, "along");
    if (!file || !walked) return 0;
    while (fgets(line, sizeof(line), file)) {
        roads = realloc(roads, sizeof(Road) * (roads_count + 1));
        Road r = { 0 };
        if (sscanf(line, "%d\t%15[^\t]\t%*d\t%*d\t%d\t%d\t%d\t%d\t%*d\t%15[^\n]", &r.id, r.kind, &r.x, &r.z, &r.end_x, &r.end_z, r.state) == 7) {
            roads[roads_count++] = r;
        }
    }
    fclose(file);
    file = walked;
    int room = 0;
    while (fgets(line, sizeof(line), file)) {
        if (steps_count == room) steps = realloc(steps, sizeof(Step) * (room = room * 2 + 1024));
        Step s = { .roof = none, .floor = none };
        if (sscanf(line, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d", &s.road, &s.along, &s.x, &s.z, &s.ground, &s.water, &s.deck,
            &s.drawn, &s.map, &s.lod, &s.roof, &s.floor) >= 10) {
            steps[steps_count++] = s;
        }
    }
    fclose(file);
    if (steps_count > 1 && steps[1].along > steps[0].along) step_blocks = steps[1].along - steps[0].along;
    return 1;
}

static void sum_up(void) {
    for (int i = 0, r = 0; i < steps_count; i++) {
        const Step* s = &steps[i];
        while (r < roads_count && roads[r].id != s->road) r++;
        if (r == roads_count) break;
        Road* road = &roads[r];
        if (!road->count++) road->first = i;
        const int over = s->deck - s->ground, wet = s->ground < s->water;
        road->off += abs(over);
        road->wet += wet;
        road->dam += wet && s->drawn >= s->water;       // solid up to the water's top
        if (over > road->fill) road->fill = over;
        if (-over > road->cut) road->cut = -over;
        const int bridge = wet || over > off_ground, tunnel = -over > headroom;
        road->bridge += bridge;
        road->open += bridge && s->drawn >= 0 && s->drawn < s->deck - 1;
        road->tunnel += tunnel;
        road->bored += tunnel && s->drawn > s->deck + headroom;
        road->filled += !wet && over > off_ground;
        road->cuts += -over > off_ground;
        road->over += s->roof != none && s->roof >= s->deck - 2;
        road->mouth += s->roof != none && s->roof >= s->ground;
        if (road->count > 1 && s->map == map_highway && s[-1].map == map_highway && abs(s->drawn - s[-1].drawn) > road->step) {
            road->step = abs(s->drawn - s[-1].drawn);
        }
    }
    // pieces: roads with steps near each other are joined
    const int reach = step_blocks > near_blocks ? step_blocks : near_blocks;
    pieces = malloc(sizeof(int) * (roads_count + 1));
    for (int i = 0; i < roads_count; i++) pieces[i] = i;
    Step** places = malloc(sizeof(Step*) * (steps_count + 1));
    for (int i = 0; i < steps_count; i++) places[i] = &steps[i];
    qsort(places, steps_count, sizeof(Step*), compare_places);
    int* road_at = malloc(sizeof(int) * (roads_count ? roads[roads_count - 1].id + 1 : 1));
    for (int i = 0; i < roads_count; i++) road_at[roads[i].id] = i;
    for (int i = 0; i < steps_count; i++) {
        for (int j = i + 1; j < steps_count && places[j]->x - places[i]->x <= reach; j++) {
            if (places[j]->road != places[i]->road && abs(places[j]->z - places[i]->z) <= reach) {
                pieces[piece_of(road_at[places[j]->road])] = piece_of(road_at[places[i]->road]);
            }
        }
    }
    free(places);
    free(road_at);
}

// every road's together
typedef struct {
    int drawn, steps, wet, dam, filled, cuts, over, mouth, fill, cut, step, bridge, open, tunnel, bored;
    int by_node, by_town, by_mountain, no_way, pieces, towns, towns_linked;
} RoadTotals;

static RoadTotals total_roads(void) {
    RoadTotals t = { 0 };
    int* sizes = calloc(roads_count + 1, sizeof(int));
    int biggest = 0;
    for (int i = 0; i < roads_count; i++) {
        const Road* r = &roads[i];
        if (!strcmp(r->state, "drawn")) {
            sizes[piece_of(i)] += r->count;
            t.drawn++;
            t.steps += r->count, t.wet += r->wet, t.dam += r->dam, t.filled += r->filled, t.cuts += r->cuts, t.over += r->over;
            t.mouth += r->mouth, t.bridge += r->bridge, t.open += r->open, t.tunnel += r->tunnel, t.bored += r->bored;
            if (r->fill > t.fill) t.fill = r->fill;
            if (r->cut > t.cut) t.cut = r->cut;
            if (r->step > t.step) t.step = r->step;
        }
        t.by_node += !strcmp(r->state, "node");
        t.by_town += !strcmp(r->state, "town");
        t.by_mountain += !strcmp(r->state, "mountain");
        t.no_way += !strcmp(r->state, "no way");
    }
    for (int i = 0; i < roads_count; i++) {
        t.pieces += sizes[i] > 0;
        if (sizes[i] > sizes[biggest]) biggest = i;
    }
    for (int i = 0; i < roads_count; i++) {
        if (strcmp(roads[i].kind, "town")) continue;
        t.towns++;
        t.towns_linked += !strcmp(roads[i].state, "drawn") && piece_of(i) == biggest;
    }
    free(sizes);
    return t;
}

static void print_roads(int each) {
    if (each) printf("%5s %-5s %6s %5s %5s %5s %5s %6s %5s %5s %5s\n", "road", "kind", "blocks", "wet", "dam", "fill", "cut", "filled",
        "cuts", "caves", "step");
    for (int i = 0; each && i < roads_count; i++) {
        const Road* r = &roads[i];
        if (!strcmp(r->state, "drawn")) printf("%5d %-5s %6d %5d %5d %5d %5d %6d %5d %5d %5d\n", r->id, r->kind, r->count * step_blocks,
            r->wet * step_blocks, r->dam * step_blocks, r->fill, r->cut, r->filled * step_blocks, r->cuts * step_blocks,
            r->over * step_blocks, r->step);
    }
    const RoadTotals t = total_roads();
    printf("roads [%d] blocks [%d] left out: node [%d] town [%d] mountain [%d] no way [%d]\n", t.drawn, t.steps * step_blocks, t.by_node,
        t.by_town, t.by_mountain, t.no_way);
    printf("wet [%d] dammed [%d] | filled over %d [%d] most [%d] | cut over %d [%d] most [%d] | over a tunnel [%d] a mouth [%d] | biggest step [%d]\n",
        t.wet * step_blocks, t.dam * step_blocks, off_ground, t.filled * step_blocks, t.fill, off_ground, t.cuts * step_blocks, t.cut,
        t.over * step_blocks, t.mouth * step_blocks, t.step);
    printf("pieces [%d], towns [%d] on the biggest piece [%d]\n", t.pieces, t.towns, t.towns_linked);
}

// the roads' numbers beside the land's (stats.c)
static void road_stats(const char* folder, Stats* stats) {
    if (!read_tables(folder)) return;
    sum_up();
    const RoadTotals t = total_roads();
    const double share = 100.0 / (t.steps ? t.steps : 1);
    add_stat(stats, "roads", "roads", t.drawn, "");
    add_stat(stats, "roads", "left out", (roads_count - t.drawn) * 100.0 / (roads_count ? roads_count : 1), "%");
    add_stat(stats, "roads", "length", t.steps * step_blocks, "blocks");
    add_stat(stats, "roads", "a road's length", t.drawn ? t.steps * step_blocks / t.drawn : 0, "blocks");
    add_stat(stats, "roads", "bridge or causeway", t.bridge * share, "%");
    add_stat(stats, "roads", "tunnel or cutting", t.tunnel * share, "%");
    // what tunks drew: a bridge open under its deck, a tunnel with ground over it
    if (steps_count && steps[0].drawn >= 0) {
        add_stat(stats, "roads", "bridge, open under it", t.open * share, "%");
        add_stat(stats, "roads", "tunnel, roofed", t.bored * share, "%");
    }
    add_stat(stats, "roads", "pieces", t.pieces, "");
    add_stat(stats, "roads", "towns on the biggest piece", t.towns ? t.towns_linked * 100.0 / t.towns : 0, "%");
}

// a block of a road's side view: its deck orange, ground brown, water blue, tunnels dark; a fill yellow, teal in water (a
//  dam), what a cut took pink
static color side_color(const Step* s, int y) {
    const int bored = s->drawn > s->deck && y > s->deck && y <= s->deck + headroom;
    if (y == s->deck) return s->map == map_highway ? (color) { 235, 120, 20, 255 } : (color) { 160, 140, 190, 255 };
    if (s->roof != none && y >= s->floor && y <= s->roof && y <= s->drawn) return (color) { 45, 32, 28, 255 };
    if (y <= s->drawn && !bored) return y <= s->ground ? (color) { 125, 98, 72, 255 } : y <= s->water ? (color) { 70, 150, 150, 255 } :
        (color) { 222, 190, 70, 255 };
    if (y <= s->ground) return (color) { 240, 180, 170, 255 };
    if (y <= s->water) return (color) { 60, 110, 220, 255 };
    return (color) { 205, 222, 236, 255 };
}

static color road_color_at(const void* land, int i, int y) {
    return side_color((const Step*) land + i, y);
}

static int draw_side(const char* folder, const Road* road) {
    if (!road->count) {
        fprintf(stderr, "!! road [%d] isn't drawn (%s)\n", road->id, road->state);
        return 0;
    }
    int low = 1000, high = -1000;
    for (int i = 0; i < road->count; i++) {
        const Step* s = &steps[road->first + i];
        const int least = s->ground < s->deck ? s->ground : s->deck, most = s->ground > s->deck ? s->ground : s->deck;
        if (least < low) low = least;
        if (most > high) high = most;
        if (s->water > high) high = s->water;
        if (s->floor != none && s->floor > -8 && s->floor < low) low = s->floor;
    }
    const Side side = { .count = road->count, .low = low - 4, .high = high + 7, .pixels = side_scale, .step_blocks = step_blocks };
    char name[64], title[256];
    snprintf(title, sizeof(title), "%s road %d from %d %d to %d %d", road->kind, road->id, road->x, road->z, road->end_x, road->end_z);
    snprintf(name, sizeof(name), "side_%d.png", road->id);
    Canvas canvas = draw_side_view(&side, title, road_color_at, &steps[road->first]);
    const int saved = save_canvas(&canvas, folder, name);
    printf("%s: %s, heights [%d to %d]\n", name, title, side.low, side.high);
    free(canvas.rgb);
    return saved;
}

static int compare_off(const void* a, const void* b) {
    const Road* r = &roads[*(const int*) a];
    const Road* s = &roads[*(const int*) b];
    return r->off != s->off ? (r->off < s->off ? 1 : -1) : r->id - s->id;
}

static int roads_main(const char* folder, int argc, char** argv) {
    if (!read_tables(folder)) {
        fprintf(stderr, "!! no roads in [%s], run bash bsh/tool.sh maps first\n", folder);
        return 1;
    }
    sum_up();
    int each = 0, ok = 1;
    for (int i = 0; i < argc; i++) each |= !strcmp(argv[i], "--roads");
    print_roads(each);
    for (int i = 0; i + 1 < argc; i++) {
        const int value = atoi(argv[i + 1]);
        if (!strcmp(argv[i], "--worst")) {
            int* order = malloc(sizeof(int) * (roads_count + 1));
            for (int k = 0; k < roads_count; k++) order[k] = k;
            qsort(order, roads_count, sizeof(int), compare_off);
            for (int k = 0; k < value && k < roads_count && roads[order[k]].count; k++) ok &= draw_side(folder, &roads[order[k]]);
            free(order);
        } else if (!strcmp(argv[i], "--road")) {
            int found = 0;
            for (int k = 0; k < roads_count; k++) if (roads[k].id == value) found = 1, ok &= draw_side(folder, &roads[k]);
            if (!found) fprintf(stderr, "!! no road [%d]\n", value);
            ok &= found;
        }
    }
    return !ok;
}
