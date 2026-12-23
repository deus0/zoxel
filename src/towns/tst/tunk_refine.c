// tst: tunk_refine, a tunk raised to a finer lod has the same maps as one made at it
//  - the explicit world's terrain, a region and the 8 round it placed (its highways look into them), 4 of its tunks:
//    one under a mountain, one in a town, one a highway crosses, one with nothing drawn on it
//  - each made at every lod, and raised there from every lod under it, and up one lod at a time: its 4 maps the same
//  - keeps what it has: with nothing drawn on it, a height changed at the coarse lod is still there at the finer one;
//    drawn on (TunkMapsDrawn), its base heights are gone and it's made again
//  - run: bash bsh/tst.sh tunk_refine
#define zox_tst_trf_seed 4243
#define zox_tst_trf_lods 5
#define zox_tst_trf_kinds 4
#define zox_tst_trf_mark 201
static const char* zox_tst_trf_names[zox_tst_trf_kinds] = { "mountain", "town", "highway", "bare" };
static const int2 zox_tst_trf_region_at = { 0, 0 };    // always settled (fun/settled.c)
static byte zox_tst_trf_stage = 0;
static int zox_tst_trf_frames = 0;
static int2 zox_tst_trf_at[zox_tst_trf_kinds];
static byte zox_tst_trf_found[zox_tst_trf_kinds];
// from a lod to a lod, the same two is one made there; [last][0] goes up one at a time to the last
static entity zox_tst_trf_tunks[zox_tst_trf_kinds][zox_tst_trf_lods][zox_tst_trf_lods];
static entity zox_tst_trf_marked = 0;

static inline byte zox_tst_trf_stepped(byte from, byte to) {
    return from == zox_tst_trf_lods - 1 && !to;
}

static inline byte zox_tst_trf_used(byte from, byte to) {
    return from <= to || zox_tst_trf_stepped(from, to);
}

// the 4 tunks: from its region's placed things and the highways through it
static void zox_tst_trf_find(ecs* world, entity terrain, entity region) {
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const entity kinds[2] = { zox_id(Mountain), zox_id(Town) };
    entity things[zox_children_capacity];
    for (byte k = 0; k < 2; k++) {
        if (zox_get_children_by_id(world, region, things, zox_children_capacity, kinds[k])) {
            const int2 at = zox_getv(things[0], BlockPosition2);
            zox_tst_trf_at[k] = (int2) { floor_div(at.x, length), floor_div(at.y, length) };
            zox_tst_trf_found[k] = 1;
        }
    }
    const uint mountains = zox_get_children_by_id(world, region, things, zox_children_capacity, zox_id(Mountain));
    for (int i = 0; i < region_dividor * region_dividor; i++) {
        const int2 tunk = { zox_tst_trf_region_at.x * region_dividor + i % region_dividor,
            zox_tst_trf_region_at.y * region_dividor + i / region_dividor };
        const int2 start = int2_scale1(tunk, length), middle = int2_add(start, int2_single(length / 2));
        byte near_mountain = 0;
        for (uint m = 0; m < mountains; m++) {
            near_mountain |= int2_distance(middle, zox_getv(things[m], BlockPosition2)) < zox_getv(things[m], Radius) + length * 2;
        }
        Highways h;
        highways_begin(&h, world, terrain, start);
        int2 ends[highway_ends_max_tunk];
        const int count = highways_in_box(&h, start, int2_add(start, int2_single(length - 1)), ends, highway_ends_max_tunk);
        if (near_mountain || highway_blocked_near(&h, middle, length * 2)) {
            continue;
        }
        float t, nearest = 1000;
        for (int k = 0; k + 1 < count; k += 2) {
            const float d = road_segment_distance((int3) { ends[k].x, 0, ends[k].y }, (int3) { ends[k + 1].x, 0, ends[k + 1].y },
                (float2) { middle.x, middle.y }, &t);
            nearest = d < nearest ? d : nearest;
        }
        const byte kind = count && nearest < 2 ? 2 : 3;
        if (!zox_tst_trf_found[kind] && (kind == 2 || !count)) {
            zox_tst_trf_at[kind] = tunk;
            zox_tst_trf_found[kind] = 1;
        }
    }
}

byte zox_tst_tunk_refine_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    int2_hashmap* regions = zox_get(terrain, RegionLinks)->value;
    if (!zox_tst_trf_stage) {
        zox_tst_regions(world, terrain, zox_tst_trf_region_at, zox_tst_trf_seed);
    }
    byte waiting = 0;
    for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) {
        const entity region = int2_hashmap_get(regions, int2_add(zox_tst_trf_region_at, (int2) { x, y }));
        if (!zox_tst_trf_stage) {
            zox_tst_generate_from(world, region, NULL, 0);
        }
        waiting |= zox_has(region, Generating);
        // its towns' roads too, a tunk in one waits on them
        entity towns[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town));
        for (uint i = 0; i < count; i++) {
            waiting |= zox_getv(towns[i], GenerateTown) != 0;
        }
    }
    if (!zox_tst_trf_stage || waiting) {
        zox_tst_trf_stage = 1;
        zox_tst_waiting = "its regions";
        return ++zox_tst_trf_frames > 600;
    }
    const entity region = int2_hashmap_get(regions, zox_tst_trf_region_at);
    if (zox_tst_trf_stage == 1) {
        zox_tst_trf_stage = 2;
        zox_tst_trf_frames = 0;
        zox_tst_trf_find(world, terrain, region);
        for (byte k = 0; k < zox_tst_trf_kinds; k++)
        for (byte from = 0; from < zox_tst_trf_lods; from++)
        for (byte to = 0; to < zox_tst_trf_lods; to++) {
            if (zox_tst_trf_found[k] && zox_tst_trf_used(from, to)) {
                const entity tunk = spawn_tunk(world, prefab_tunk2, terrain, region, zox_tst_trf_at[k], 0,
                    zox_tst_trf_stepped(from, to) ? 0 : from);
                zox_add(tunk, Generating);
                zox_tst_trf_tunks[k][from][to] = tunk;
            }
        }
        if (zox_tst_trf_found[3]) {
            zox_tst_trf_marked = spawn_tunk(world, prefab_tunk2, terrain, region, zox_tst_trf_at[3], 0, 1);
            const byte marks[4] = { zox_tst_trf_mark, zox_tst_trf_mark, zox_tst_trf_mark, zox_tst_trf_mark };
            from_array_HeightMap(zox_getm(zox_tst_trf_marked, HeightMap), 1, marks);
            zox_setv(zox_tst_trf_marked, TunkLod, 2);
            zox_add(zox_tst_trf_marked, Generating);
        }
        zox_tst_waiting = "its tunks";
        return 0;
    }
    // each made, then raised to its lod, at once or one at a time
    byte done = !zox_valid(zox_tst_trf_marked) || !zox_has(zox_tst_trf_marked, Generating);
    for (byte k = 0; k < zox_tst_trf_kinds; k++)
    for (byte from = 0; from < zox_tst_trf_lods; from++)
    for (byte to = 0; to < zox_tst_trf_lods; to++) {
        const entity tunk = zox_tst_trf_tunks[k][from][to];
        if (!tunk) {
            continue;
        }
        const byte stepped = zox_tst_trf_stepped(from, to), target = stepped ? from : to;
        const byte lod = zox_getv(tunk, TunkLod);
        if (zox_has(tunk, Generating)) {
            done = 0;
        } else if (lod < target) {
            zox_setv(tunk, TunkLod, stepped ? lod + 1 : target);
            zox_add(tunk, Generating);
            done = 0;
        }
    }
    return done || ++zox_tst_trf_frames > 1200;
}

void zox_tst_tunk_refine_check(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    zox_tst_check(zox_getv(terrain, NodeDepth) == zox_tst_trf_lods - 1, "its terrain's depth is [%i]", zox_getv(terrain, NodeDepth));
    for (byte k = 0; k < zox_tst_trf_kinds; k++) {
        zox_tst_check(zox_tst_trf_found[k], "no [%s] tunk in its region", zox_tst_trf_names[k]);
        if (!zox_tst_trf_found[k]) {
            continue;
        }
        int unfinished = 0, wrong[4] = { 0 }, columns = 0, towns = 0, highways = 0;
        for (byte from = 0; from < zox_tst_trf_lods; from++)
        for (byte to = 0; to < zox_tst_trf_lods; to++) {
            const entity tunk = zox_tst_trf_tunks[k][from][to];
            if (!tunk || from == to) {
                continue;
            }
            const byte lod = zox_tst_trf_stepped(from, to) ? from : to;
            const entity made = zox_tst_trf_tunks[k][lod][lod];
            unfinished += zox_has(tunk, Generating) || zox_has(made, Generating) || !made_HeightMap(zox_get(tunk, HeightMap), lod) ||
                !made_BiomeMap(zox_get(tunk, BiomeMap), lod) || !made_VegetationMap(zox_get(tunk, VegetationMap), lod) ||
                !made_TownMap(zox_get(tunk, TownMap), lod);
            for (int i = 0; i < 1 << (lod * 2); i++) {
                const byte2 p = { i & ((1 << lod) - 1), i >> lod };
                const byte town = getv_TownMap(zox_get(made, TownMap), lod, p);
                wrong[0] += getv_HeightMap(zox_get(tunk, HeightMap), lod, p) != getv_HeightMap(zox_get(made, HeightMap), lod, p);
                wrong[1] += getv_BiomeMap(zox_get(tunk, BiomeMap), lod, p) != getv_BiomeMap(zox_get(made, BiomeMap), lod, p);
                wrong[2] += getv_VegetationMap(zox_get(tunk, VegetationMap), lod, p) !=
                    getv_VegetationMap(zox_get(made, VegetationMap), lod, p);
                wrong[3] += getv_TownMap(zox_get(tunk, TownMap), lod, p) != town;
                columns++;
                towns += town && town != zox_town_type_highway;
                highways += town == zox_town_type_highway;
            }
        }
        const byte drawn = zox_has(zox_tst_trf_tunks[k][zox_tst_trf_lods - 1][zox_tst_trf_lods - 1], TunkMapsDrawn);
        zox_log("[tst] [metric] tunk_refine [%s] at [%i %i] columns [%i], in a town [%i], on a highway [%i], drawn [%i]",
            zox_tst_trf_names[k], zox_tst_trf_at[k].x, zox_tst_trf_at[k].y, columns, towns, highways, drawn);
        zox_tst_check(!unfinished, "[%s]: [%i] raised tunks' maps aren't at their lod", zox_tst_trf_names[k], unfinished);
        zox_tst_check(!wrong[0] && !wrong[1] && !wrong[2] && !wrong[3], "[%s]: raised maps differ from made ones, heights [%i] "
            "biomes [%i] vegetation [%i] towns [%i] of [%i] columns", zox_tst_trf_names[k], wrong[0], wrong[1], wrong[2], wrong[3], columns);
        zox_tst_check(drawn == (k != 3), "[%s]: its maps drawn on is [%i]", zox_tst_trf_names[k], drawn);
        zox_tst_check((k != 1 || towns) && (k != 2 || highways), "[%s]: none of it on its tunk", zox_tst_trf_names[k]);
    }
    if (zox_valid(zox_tst_trf_marked)) {
        int kept = 0;
        for (byte i = 0; i < 4; i++) {
            kept += getv_HeightMap(zox_get(zox_tst_trf_marked, HeightMap), 1, (byte2) { i & 1, i >> 1 }) == zox_tst_trf_mark;
        }
        zox_tst_check(kept == 4, "[%i] of 4 heights it had were kept", kept);
        zox_tst_check(getv_HeightMap(zox_get(zox_tst_trf_marked, HeightMap), 2, (byte2) { 1, 1 }) != zox_tst_trf_mark,
            "a column it didn't have has another's height");
    }
}

void zox_tsts_tunk_refine(ecs* world) {
    zox_tst_add("tunk_refine", zox_tst_tunk_refine_ready, zox_tst_tunk_refine_check, 60);
    zox_tst_set_setup("tunk_refine", NULL, 1);
}
