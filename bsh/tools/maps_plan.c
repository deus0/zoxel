// The roads of a maps dump summed up, and drawn from the side (bsh/tools/maps.sh, the tables: src/towns/dbg/maps_plan.c)
//  - maps_plan <folder>: the roads as a whole: how much is dammed, filled and cut, roads over tunnels, steps, and how
//    many pieces they're in (a town off the biggest can't be walked to by road); --roads: a line a road too
//  - maps_plan <folder> --worst <n>: side views of the n roads whose decks are farthest off their ground, or
//    --road <id>: side_<id>.png, scale pixels a block, a line every 8 blocks up, darkest at 0
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// the engine's own png writer
typedef uint8_t byte;
typedef unsigned int uint;
typedef struct { byte r, g, b, a; } color;
#include "../../src/graphics/fun/png.c"

#define scale 5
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
    long off;                           // how far its deck is off its ground, summed
} Road;

static Step* steps;
static Road* roads;
static int steps_count, roads_count;
static int* pieces;     // a road's piece, by union

static FILE* table(const char* folder, const char* name) {
    char path[1024], line[1024];
    snprintf(path, sizeof(path), "%s/%s.tsv", folder, name);
    FILE* file = fopen(path, "r");
    if (!file || !fgets(line, sizeof(line), file)) {
        fprintf(stderr, "!! no table [%s], run bash bsh/tool.sh maps first\n", path);
        exit(1);
    }
    return file;
}

static int piece_of(int i) {
    while (pieces[i] != i) i = pieces[i] = pieces[pieces[i]];
    return i;
}

static int compare_places(const void* a, const void* b) {
    const Step* s = *(Step* const*) a;
    const Step* t = *(Step* const*) b;
    return s->x != t->x ? s->x - t->x : s->z - t->z;
}

static void read_tables(const char* folder) {
    char line[1024];
    FILE* file = table(folder, "highways");
    while (fgets(line, sizeof(line), file)) {
        roads = realloc(roads, sizeof(Road) * (roads_count + 1));
        Road r = { 0 };
        if (sscanf(line, "%d\t%15[^\t]\t%*d\t%*d\t%d\t%d\t%d\t%d\t%*d\t%15[^\n]", &r.id, r.kind, &r.x, &r.z, &r.end_x, &r.end_z, r.state) == 7) {
            roads[roads_count++] = r;
        }
    }
    fclose(file);
    file = table(folder, "along");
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
        road->filled += !wet && over > off_ground;
        road->cuts += -over > off_ground;
        road->over += s->roof != none && s->roof >= s->deck - 2;
        road->mouth += s->roof != none && s->roof >= s->ground;
        if (road->count > 1 && s->map == map_highway && s[-1].map == map_highway && abs(s->drawn - s[-1].drawn) > road->step) {
            road->step = abs(s->drawn - s[-1].drawn);
        }
    }
    // pieces: roads with steps near each other are joined
    pieces = malloc(sizeof(int) * (roads_count + 1));
    for (int i = 0; i < roads_count; i++) pieces[i] = i;
    Step** places = malloc(sizeof(Step*) * (steps_count + 1));
    for (int i = 0; i < steps_count; i++) places[i] = &steps[i];
    qsort(places, steps_count, sizeof(Step*), compare_places);
    int* road_at = malloc(sizeof(int) * (roads_count ? roads[roads_count - 1].id + 1 : 1));
    for (int i = 0; i < roads_count; i++) road_at[roads[i].id] = i;
    for (int i = 0; i < steps_count; i++) {
        for (int j = i + 1; j < steps_count && places[j]->x - places[i]->x <= near_blocks; j++) {
            if (places[j]->road != places[i]->road && abs(places[j]->z - places[i]->z) <= near_blocks) {
                pieces[piece_of(road_at[places[j]->road])] = piece_of(road_at[places[i]->road]);
            }
        }
    }
    free(places);
    free(road_at);
}

static void print_roads(int each) {
    if (each) printf("%5s %-5s %6s %5s %5s %5s %5s %6s %5s %5s %5s\n", "road", "kind", "blocks", "wet", "dam", "fill", "cut", "filled",
        "cuts", "caves", "step");
    int drawn = 0, blocks = 0, wet = 0, dam = 0, filled = 0, cuts = 0, over = 0, mouth = 0, fill = 0, cut = 0, step = 0, towns = 0, towns_linked = 0;
    int by_node = 0, by_town = 0, by_mountain = 0, no_way = 0, pieces_count = 0, biggest = -1;
    int* sizes = calloc(roads_count + 1, sizeof(int));
    for (int i = 0; i < roads_count; i++) {
        const Road* r = &roads[i];
        if (!strcmp(r->state, "drawn")) {
            sizes[piece_of(i)] += r->count;
            if (each) printf("%5d %-5s %6d %5d %5d %5d %5d %6d %5d %5d %5d\n", r->id, r->kind, r->count, r->wet, r->dam, r->fill, r->cut,
                r->filled, r->cuts, r->over, r->step);
            drawn++;
            blocks += r->count, wet += r->wet, dam += r->dam, filled += r->filled, cuts += r->cuts, over += r->over, mouth += r->mouth;
            if (r->fill > fill) fill = r->fill;
            if (r->cut > cut) cut = r->cut;
            if (r->step > step) step = r->step;
        }
        by_node += !strcmp(r->state, "node");
        by_town += !strcmp(r->state, "town");
        by_mountain += !strcmp(r->state, "mountain");
        no_way += !strcmp(r->state, "no way");
    }
    for (int i = 0; i < roads_count; i++) {
        pieces_count += sizes[i] > 0;
        if (biggest < 0 || sizes[i] > sizes[biggest]) biggest = i;
    }
    for (int i = 0; i < roads_count; i++) {
        if (!strcmp(roads[i].kind, "town")) {
            towns++;
            towns_linked += !strcmp(roads[i].state, "drawn") && piece_of(i) == biggest;
        }
    }
    printf("roads [%d] blocks [%d] left out: node [%d] town [%d] mountain [%d] no way [%d]\n", drawn, blocks, by_node, by_town, by_mountain, no_way);
    printf("wet [%d] dammed [%d] | filled over %d [%d] most [%d] | cut over %d [%d] most [%d] | over a tunnel [%d] a mouth [%d] | biggest step [%d]\n",
        wet, dam, off_ground, filled, fill, off_ground, cuts, cut, over, mouth, step);
    printf("pieces [%d], towns [%d] on the biggest piece [%d]\n", pieces_count, towns, towns_linked);
    free(sizes);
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
    low -= 4, high += 7;
    const int width = road->count * scale, height = (high - low + 1) * scale;
    byte* image = malloc((size_t) width * height * 3);
    for (int i = 0; i < road->count; i++) {
        for (int y = low; y <= high; y++) {
            const color c = side_color(&steps[road->first + i], y);
            for (int py = 0; py < scale; py++) for (int px = 0; px < scale; px++) {
                const int by = py || y % 8 ? 0 : y ? 18 : 60;
                byte* p = &image[((size_t) ((high - y) * scale + py) * width + i * scale + px) * 3];
                p[0] = c.r > by ? c.r - by : 0;
                p[1] = c.g > by ? c.g - by : 0;
                p[2] = c.b > by ? c.b - by : 0;
            }
        }
    }
    char path[1024];
    snprintf(path, sizeof(path), "%s/side_%d.png", folder, road->id);
    const int saved = zox_save_png(path, image, width, height);
    printf("side_%d.png: [%s] road from [%d %d] to [%d %d], heights [%d to %d]\n", road->id, road->kind, road->x, road->z, road->end_x,
        road->end_z, low, high);
    free(image);
    return saved;
}

static int compare_off(const void* a, const void* b) {
    const Road* r = &roads[*(const int*) a];
    const Road* s = &roads[*(const int*) b];
    return r->off != s->off ? (r->off < s->off ? 1 : -1) : r->id - s->id;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: maps_plan <folder> [--roads] [--worst <n>] [--road <id>]\n");
        return 2;
    }
    read_tables(argv[1]);
    sum_up();
    int each = 0, ok = 1;
    for (int i = 2; i < argc; i++) each |= !strcmp(argv[i], "--roads");
    print_roads(each);
    for (int i = 2; i + 1 < argc; i++) {
        const int value = atoi(argv[i + 1]);
        if (!strcmp(argv[i], "--worst")) {
            int* order = malloc(sizeof(int) * (roads_count + 1));
            for (int k = 0; k < roads_count; k++) order[k] = k;
            qsort(order, roads_count, sizeof(int), compare_off);
            for (int k = 0; k < value && k < roads_count && roads[order[k]].count; k++) ok &= draw_side(argv[1], &roads[order[k]]);
            free(order);
        } else if (!strcmp(argv[i], "--road")) {
            int found = 0;
            for (int k = 0; k < roads_count; k++) if (roads[k].id == value) found = 1, ok &= draw_side(argv[1], &roads[k]);
            if (!found) fprintf(stderr, "!! no road [%d]\n", value);
            ok &= found;
        }
    }
    return !ok;
}
