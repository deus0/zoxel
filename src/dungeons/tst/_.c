// tst: dungeons_spawn, a region waiting on its dungeons places them (dungeons_spawn_system), then its population
//  - bare regions under a bare terrain, one seed: A at 0, B 1024 along, C with a town where A's first dungeon went,
//      D finished generating
//  - A: 1 to its seed's count of dungeons, none overlapping, its state on to population
//  - B: A's dungeons, moved with it (seeded by the region's seed, not its place or the frame)
//  - C: its dungeons avoid its town; D: untouched, no dungeons
#define zox_tst_dungeons_seed 4321
enum { zox_tst_dungeons_a, zox_tst_dungeons_b, zox_tst_dungeons_c, zox_tst_dungeons_d, zox_tst_dungeons_count };
static entity zox_tst_dungeons_regions[zox_tst_dungeons_count];
static const int2 zox_tst_dungeons_shift = { 1024, 0 };

static entity zox_tst_dungeons_region(ecs* world, entity terrain, int2 position, byte state) {
    const entity e = zox_new();
    zox_add(e, Region);
    zox_set_parent(world, e, terrain);
    zox_setv(e, Seed, zox_tst_dungeons_seed);
    zox_setv(e, BlockPosition2, position);
    zox_setv(e, BlockSize2, int2_single(512));
    zox_setv(e, GenerateRegion, state);
    return e;
}

static byte zox_tst_dungeons_overlaps(const RegionZones* zones) {
    int overlaps = 0;
    for (int a = 0; a < zones->rects; a++) {
        for (int b = 0; b < a; b++) {
            const int2 p = zones->rect_positions[a], q = zones->rect_positions[b];
            const byte2 s = zones->rect_sizes[a], t = zones->rect_sizes[b];
            overlaps += abs(p.x - q.x) < (s.x + t.x) / 2 && abs(p.y - q.y) < (s.y + t.y) / 2;
        }
    }
    return overlaps;
}

static byte zox_tst_dungeons_spawn_ready(ecs* world) {
    entity* regions = zox_tst_dungeons_regions;
    if (!regions[0]) {
        const entity terrain = zox_new();
        regions[zox_tst_dungeons_a] = zox_tst_dungeons_region(world, terrain, int2_zero, zox_generate_region_dungeons);
        regions[zox_tst_dungeons_b] = zox_tst_dungeons_region(world, terrain, zox_tst_dungeons_shift, zox_generate_region_dungeons);
        regions[zox_tst_dungeons_d] = zox_tst_dungeons_region(world, terrain, int2_zero, zox_generate_region_end);
        return 0;
    }
    if (!regions[zox_tst_dungeons_c]) {
        // C's town, where A's first dungeon went (C spawns a frame on: zones are its children)
        RegionZones a;
        region_zones_find(world, regions[zox_tst_dungeons_a], &a);
        zox_tst_check(a.rects, "A placed no dungeons");
        if (!a.rects) {
            return 1;
        }
        regions[zox_tst_dungeons_c] = zox_tst_dungeons_region(world, zox_get_parent(world, regions[0]), int2_zero, zox_generate_region_dungeons);
        const entity town = zox_new();
        zox_set_parent(world, town, regions[zox_tst_dungeons_c]);
        zox_add(town, PlacementZone);
        zox_setv(town, BlockPosition2, a.rect_positions[0]);
        zox_setv(town, ZoneSize, a.rect_sizes[0]);
        return 0;
    }
    return 1;
}

static void zox_tst_dungeons_spawn_check(ecs* world) {
    RegionZones zones[zox_tst_dungeons_count];
    for (int i = 0; i < zox_tst_dungeons_count; i++) {
        region_zones_find(world, zox_tst_dungeons_regions[i], &zones[i]);
    }
    const RegionZones* a = &zones[zox_tst_dungeons_a];
    const int count = seed_range(zox_tst_dungeons_seed, 1, 9);
    zox_log("[tst] [metric] dungeons_spawn [%i] of [%i] placed, C [%i] with its town", a->rects, count, zones[zox_tst_dungeons_c].rects);
    zox_tst_check(a->rects >= 1 && a->rects <= count, "A placed [%i] dungeons, its seed's count is [%i]", a->rects, count);
    zox_tst_check(!zox_tst_dungeons_overlaps(a), "A's dungeons overlap");
    for (int i = 0; i < zox_tst_dungeons_d; i++) {
        zox_tst_check(zox_getv(zox_tst_dungeons_regions[i], GenerateRegion) == zox_generate_region_population,
            "region [%i] didn't go on to its population", i);
    }
    const RegionZones* b = &zones[zox_tst_dungeons_b];
    byte moved = b->rects == a->rects;
    for (int j = 0; moved && j < a->rects; j++) {
        moved = int2_equals(b->rect_positions[j], int2_add(a->rect_positions[j], zox_tst_dungeons_shift)) &&
            b->rect_sizes[j].x == a->rect_sizes[j].x && b->rect_sizes[j].y == a->rect_sizes[j].y;
    }
    zox_tst_check(moved, "B's [%i] dungeons aren't A's [%i] moved with it", b->rects, a->rects);
    const RegionZones* c = &zones[zox_tst_dungeons_c];
    zox_tst_check(c->rects > 1, "C placed no dungeons beside its town");
    zox_tst_check(!zox_tst_dungeons_overlaps(c), "C's dungeons overlap its town or each other");
    zox_tst_check(zox_getv(zox_tst_dungeons_regions[zox_tst_dungeons_d], GenerateRegion) == zox_generate_region_end,
        "D, finished generating, started again");
    zox_tst_check(!zones[zox_tst_dungeons_d].rects, "D, finished generating, placed [%i] dungeons", zones[zox_tst_dungeons_d].rects);
}

void zox_tsts_dungeons() {
    zox_tst_add("dungeons_spawn", zox_tst_dungeons_spawn_ready, zox_tst_dungeons_spawn_check, 10);
    zox_tst_set_setup("dungeons_spawn", NULL, 1);
}
