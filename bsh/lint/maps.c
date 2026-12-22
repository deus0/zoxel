#define main maps_main
#include "../tools/maps/_.c"
#undef main

static int checks, failures;

static void check(int passed, const char* what) {
    checks++;
    failures += !passed;
    if (!passed) fprintf(stderr, "%s\n", what);
}

static double stat_of(const Stats* stats, const char* group, const char* name) {
    const Stat* s = find_stat(stats, group, name);
    return s ? s->value : -1;
}

static void write_text(const char* folder, const char* name, const char* text) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    FILE* file = fopen(path, "w");
    fputs(text, file);
    fclose(file);
}

static void write_map(const char* folder, const char* name, const byte* rgb, int2 size) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s.bmp", folder, name);
    check(zox_save_bmp(path, rgb, size), "a map is written");
}

// a map that repeats every 7 pixels along x and never along z, one of a legend, two towns
static void check_stats(const char* folder) {
    const int2 size = { 80, 48 };
    byte tiles[80 * 48 * 3], halves[80 * 48 * 3];
    uint random = 1;
    for (int y = 0; y < size.y; y++) for (int x = 0; x < size.x; x++) {
        byte* tile = &tiles[(y * size.x + x) * 3];
        random = random * 1103515245u + 12345u;
        for (int k = 0; k < 3; k++) tile[k] = x < 7 ? (random >> 16) % 4 * 60 : tile[k - 7 * 3];
        memset(&halves[(y * size.x + x) * 3], x < 60 ? 10 : 200, 3);
    }
    write_map(folder, "tiles", tiles, size);
    write_map(folder, "halves", halves, size);
    write_map(folder, "older", halves, size);
    write_text(folder, "dump.tsv", "fact\tvalue\nscale\t2\nstart_x\t0\nstart_z\t0\nmap\ttiles\nmap\thalves\n");
    write_text(folder, "legend.tsv", "map\tvalue\tname\tr\tg\tb\nhalves\t0\tforest\t10\t10\t10\nhalves\t1\tdunes\t200\t200\t200\n");
    write_text(folder, "zones.tsv", "region_x\tregion_z\tkind\tx\tz\n0\t0\ttown\t30\t40\n0\t0\tmountain\t1\t1\n0\t0\ttown\t30\t100\n");
    stats_main(folder);
    const Stats stats = load_stats(folder);
    check(stat_of(&stats, "tiles", "repeats along x") == 14, "a map repeating every 7 pixels says 14 blocks");
    check(stat_of(&stats, "tiles", "repeats along z") == 0, "it doesn't repeat along z");
    check(stat_of(&stats, "halves", "forest") == 75, "a legend's colour has its share by name");
    check(stat_of(&stats, "halves", "patches") == 2, "two patches");
    check(!find_stat(&stats, "older", "patches"), "a map the dump doesn't list is left out");
    check(stat_of(&stats, "towns", "nearest to the start") == 50, "the nearest town to the start");
    check(stat_of(&stats, "towns", "to the nearest other, median") == 60, "towns' distances");
}

// a dump and one with 5 pixels of its map changed
static void check_compare(const char* before, const char* after) {
    const int2 size = { 80, 48 };
    byte tiles[80 * 48 * 3];
    const Map map = load_map(before, "tiles");
    for (int i = 0; i < size.x * size.y; i++) for (int k = 0; k < 3; k++) tiles[i * 3 + k] = map.cells[i] >> (16 - k * 8);
    for (int i = 0; i < 5; i++) tiles[i * 700 * 3] ^= 1;
    write_map(after, "tiles", tiles, size);
    const Dump a = load_dump(before), b = load_dump(after);
    check(compare_map(&a, &b, find_map(&a, "tiles"), find_map(&b, "tiles"), after) == 5, "5 changed pixels");
    check(compare_map(&a, &a, find_map(&a, "tiles"), find_map(&a, "tiles"), after) == 0, "the same map has none");
}

// four columns: a road on the land, a bridge, a tunnel, a cave under the land
static void check_slice(const char* folder) {
    write_text(folder, "legend.tsv", "map\tvalue\tname\tr\tg\tb\nslice\t1\tstone\t90\t90\t90\nslice\t2\troad\t100\t90\t80\n");
    write_text(folder, "slice.tsv", "along\tx\tz\tground\twater\tmap\n0\t0\t0\t4\t0\t9\n1\t1\t0\t2\t0\t9\n2\t2\t0\t9\t0\t9\n3\t3\t0\t9\t0\t0\n");
    write_text(folder, "slice_runs.tsv", "along\tfrom\tto\tkind\tblock\n"
        "0\t0\t3\tblock\t1\n0\t4\t4\tblock\t2\n0\t5\t9\tsky\t0\n"
        "1\t0\t2\tblock\t1\n1\t3\t4\topen\t0\n1\t5\t5\tblock\t2\n1\t6\t9\tsky\t0\n"
        "2\t0\t3\tblock\t1\n2\t4\t4\tblock\t2\n2\t5\t6\topen\t0\n2\t7\t9\tblock\t1\n"
        "3\t0\t3\tblock\t1\n3\t4\t5\tcave\t0\n3\t6\t9\tblock\t1\n");
    Slice s = { 0 };
    check(read_slice(folder, &s) && s.count == 4, "a slice is read");
    const char* whats[] = { "road", "bridge", "tunnel", "cave" };
    for (int i = 0; i < s.count; i++) for (int k = 0; k < 4; k++) check(slice_has(&s, i, whats[k]) == (i == k), whats[k]);
}

static void check_cost(const char* folder) {
    write_text(folder, "cost.tsv", "kind\tstep\tms\truns\trows\ntunks\theights\t6.0\t9\t9\nchunks\tcaves\t4.0\t1\t1\n");
    write_text(folder, "made.tsv", "kind\tlod\tcount\ntunks\t0\t2\ntunks\t4\t1\n");
    Stats stats = { 0 };
    cost_stats(folder, &stats);
    const Stat* each = find_stat(&stats, "cost each", "tunks heights");
    check(each && each->value == 2000, "a step's time is shared by the tunks of every lod");
    check(find_stat(&stats, "cost", "chunks caves") && !find_stat(&stats, "cost each", "chunks caves"), "none made, none each");
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    check_stats(argv[1]);
    check_compare(argv[1], argv[2]);
    const Dump repeating = load_dump(argv[1]);
    check(!strcmp(read_world(&repeating).odd, "repeats"), "a sheet marks a world that repeats, and nothing else of it");
    check_slice(argv[2]);
    check_cost(argv[2]);
    printf("[tst] [lint_maps] %s [%i] checks, [%i] failed\n", failures ? "FAILED" : "PASSED", checks, failures);
    return failures > 0;
}
