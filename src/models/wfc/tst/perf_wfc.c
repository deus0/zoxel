// tst: perf_wfc, wave function collapse's speed (fun/wfc.c) on a made up critter, the critters' rules (wfc_rules_all)
//  - the source: feet, legs, a body, a head, two eyes, a beak and a one voxel mark (rare voxels: features), 8 x 12 x 8;
//    the mark sits where a box 6 wide or 10 tall samples past it (x 5, y 8)
//  - seeds 1 to 12, boxes from smaller than the source (one voxel eyes skipped by sampling) to bigger: each one's ms,
//    the slowest and the total
//  - checks: every seed makes a model by wfc (not the source stretched, its last resort) that keeps its eyes and beak;
//    compare the ms to doc/stats/results.md
//  - pure logic on the main menu; run: bash bsh/tst.sh perf_wfc
#define zox_tst_pw_source_size (int3) { 8, 12, 8 }
#define zox_tst_pw_seeds 12

byte zox_tst_perf_wfc_ready(ecs* world) {
    (void) world;
    return 1;
}

static inline void zox_tst_pw_box(byte* g, int3 s, int3 a, int3 b, byte v) {
    for (int x = a.x; x <= b.x; x++)
    for (int y = a.y; y <= b.y; y++)
    for (int z = a.z; z <= b.z; z++) {
        g[x + y * s.x + z * s.x * s.y] = v;
    }
}

void zox_tst_pw_source(byte* g) {
    const int3 s = zox_tst_pw_source_size;
    memset(g, 0, s.x * s.y * s.z);
    zox_tst_pw_box(g, s, (int3) { 1, 0, 2 }, (int3) { 2, 0, 5 }, 2);      // feet
    zox_tst_pw_box(g, s, (int3) { 5, 0, 2 }, (int3) { 6, 0, 5 }, 2);
    zox_tst_pw_box(g, s, (int3) { 2, 1, 3 }, (int3) { 2, 2, 3 }, 2);      // legs
    zox_tst_pw_box(g, s, (int3) { 5, 1, 3 }, (int3) { 5, 2, 3 }, 2);
    zox_tst_pw_box(g, s, (int3) { 1, 3, 1 }, (int3) { 6, 7, 6 }, 1);      // body
    zox_tst_pw_box(g, s, (int3) { 2, 8, 2 }, (int3) { 5, 11, 5 }, 1);     // head
    g[2 + 10 * s.x + 6 * s.x * s.y] = 3;                                // eyes
    g[5 + 10 * s.x + 6 * s.x * s.y] = 3;
    zox_tst_pw_box(g, s, (int3) { 3, 9, 6 }, (int3) { 4, 9, 7 }, 4);      // beak
    g[5 + 8 * s.x + 5 * s.x * s.y] = 5;                                 // a mark
}

void zox_tst_perf_wfc_check(ecs* world) {
    (void) world;
    const int3 s = zox_tst_pw_source_size;
    byte source[8 * 12 * 8];
    zox_tst_pw_source(source);
    double total = 0, slowest = 0;
    uint slowest_seed = 0;
    for (uint seed = 1; seed <= zox_tst_pw_seeds; seed++) {
        const int3 size = { 6 + seed % 5, 10 + seed % 5, 6 + (seed / 3) % 4 };
        const int cells = size.x * size.y * size.z;
        byte* out = calloc(cells, 1);
        const double begin = current_time_in_seconds();
        const byte made = wfc_generate(source, s, out, size, seed, wfc_rules_all, wfc_patch_size);
        const double ms = (current_time_in_seconds() - begin) * 1000;
        // the source stretched to the box (wfc_generate's last resort): a wfc model isn't it
        int solid = 0, stretched = 1;
        byte kept[6] = { 0 };
        for (int i = 0; i < cells; i++) {
            const int3 c = { i % size.x, (i / size.x) % size.y, i / (size.x * size.y) };
            solid += out[i] != 0;
            kept[out[i] < 6 ? out[i] : 0] = 1;
            stretched &= out[i] == source[c.x * s.x / size.x + (c.y * s.y / size.y) * s.x + (c.z * s.z / size.z) * s.x * s.y];
        }
        free(out);
        zox_tst_check(!stretched, "seed [%u] box [%ix%ix%i]: wfc made nothing, the source stretched", seed, size.x, size.y, size.z);
        zox_tst_check(kept[3] && kept[4] && kept[5], "seed [%u] box [%ix%ix%i]: lost a feature (eyes [%i] beak [%i] mark [%i])",
            seed, size.x, size.y, size.z, kept[3], kept[4], kept[5]);
        total += ms;
        if (ms > slowest) {
            slowest = ms;
            slowest_seed = seed;
        }
        zox_log("[tst] [metric] perf_wfc seed [%u] box [%ix%ix%i]: [%.1f] ms, made [%i], [%i] solid", seed, size.x, size.y,
            size.z, ms, made, solid);
        zox_tst_check(solid > 0, "seed [%u] made no model", seed);
    }
    zox_log("[tst] [metric] perf_wfc: [%.1f] ms for [%i] seeds, the slowest [%.1f] ms (seed [%u])", total,
        zox_tst_pw_seeds, slowest, slowest_seed);
    zox_tst_perf("all_seeds", total, "ms");
    zox_tst_perf("slowest_seed", slowest, "ms");
}
