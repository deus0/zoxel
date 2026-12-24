#define zox_tst_continent_seeds 40      // the fewest or so with both a nearly dry and a nearly drowned one (37)

// tst: continent_land, what the seeds' continents have: dry land where the world starts, some more land and some more sea,
//  the next one's land running on from theirs
//  - run: bash bsh/tst.sh continent_land
byte zox_tst_continent_land_ready(ecs* world) {
    (void) world;
    int wet_middles = 0, few = 0;
    float least = 1, most = 0, all = 0;
    lint inside = 0, across = 0;
    for (int seed = 0; seed < zox_tst_continent_seeds; seed++) {
        continent_plan c, east;
        continent_sheet_plan(seed, int2_zero, &c);
        continent_sheet_plan(seed, (int2) { 1, 0 }, &east);
        int land = 0;
        for (int i = 0; i < 32 * 32; i++) {
            const int x = i % 32, y = i / 32;
            wet_middles += x >= 15 && x <= 16 && y >= 15 && y <= 16 && c.land[i] <= continent_sea_level;
            land += east.land[i] > continent_sea_level;
        }
        for (int y = 0; y < 32; y++) {
            across += abs(c.land[31 + y * 32] - east.land[y * 32]);
            inside += abs(c.land[30 + y * 32] - c.land[31 + y * 32]);
        }
        const float share = land / (32 * 32.0f);
        least = float_min(least, share);
        most = float_max(most, share);
        all += share / zox_tst_continent_seeds;
        few += c.count < continent_plates_min || c.count > continent_plates_max;
    }
    zox_log("[tst] continent land shares [%.2f] to [%.2f], [%.2f] on average, steps over a line [%.1f] and by it [%.1f]",
        least, most, all, across / (zox_tst_continent_seeds * 32.0f), inside / (zox_tst_continent_seeds * 32.0f));
    zox_tst_check(!wet_middles, "[%i] cells at a world's middle are under the sea", wet_middles);
    zox_tst_check(all > 0.35f && all < 0.65f && least < 0.2f && most > 0.8f, "land is [%.2f] of them, [%.2f] to [%.2f]",
        all, least, most);
    zox_tst_check(across < inside * 1.2f, "land steps [%.2f] times as much over the line between two",
        across / (float) inside);
    zox_tst_check(!few, "[%i] continents have too few or too many plates", few);
    return 1;
}

// tst: continent_maps, a continent's entity ends with its plates as children and its maps the same as its seed makes
//  - run: bash bsh/tst.sh continent_maps
byte zox_tst_continent_maps_ready(ecs* world) {
    static entity e = 0;
    if (!e) {
        const entity terrain = zox_new();
        zox_setv(terrain, Seed, 666);
        e = spawn_continent(world, prefab_continent, terrain, position_seed2(666, int2_one), int2_one);
        zox_add(e, Generating);
        return 0;
    }
    if (zox_has(e, Generating)) {
        return 0;
    }
    continent_plan c;
    continent_sheet_plan(666, int2_one, &c);
    entity plates[continent_plates_max];
    const uint count = zox_get_children_by_id(world, e, plates, continent_plates_max, zox_id(LandPlate));
    zox_tst_check(count == c.count, "it has [%i] plates, not [%i]", count, c.count);
    const LandMap* land = zox_get(e, LandMap);
    const UpliftMap* uplift = zox_get(e, UpliftMap);
    zox_tst_check(made_LandMap(land, continent_map_depth) && made_UpliftMap(uplift, continent_map_depth), "its maps aren't made");
    int off = 0;
    for (int i = 0; i < 32 * 32; i++) {
        const byte2 at = { i % 32, i / 32 };
        off += getv_LandMap(land, continent_map_depth, at) != c.land[i];
        off += getv_UpliftMap(uplift, continent_map_depth, at) != c.uplift[i];
        off += getv_TemperatureMap(zox_get(e, TemperatureMap), continent_map_depth, at) != c.climate[i].x;
        off += getv_HumidityMap(zox_get(e, HumidityMap), continent_map_depth, at) != c.climate[i].y;
    }
    zox_tst_check(!off, "[%i] cells of its maps are another continent's", off);
    return 1;
}
