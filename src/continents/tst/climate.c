// tst: continent_climate, what the seeds' continents have: a mild middle unless it's high, a warm side and a cold one, both running on into the
//  next one; high land colder; rain: a coast facing the wind wet, land far in dry, behind high land drier than that
//  - run: bash bsh/tst.sh continent_climate
#define zox_tst_climate_seeds 40

static float zox_tst_rain(const byte* lands) {
    return continent_rain(lands, continent_rain_reach + 1);
}

byte zox_tst_continent_climate_ready(ecs* world) {
    (void) world;
    int extreme_middles = 0, plain = 0;
    float warmest = 0, coldest = 0;
    lint inside = 0, across = 0;
    for (int seed = 0; seed < zox_tst_climate_seeds; seed++) {
        zox_tst_Continent c, east;
        zox_tst_continent_make(seed, int2_zero, &c);
        zox_tst_continent_make(seed, (int2) { 1, 0 }, &east);
        byte warm = 0, cold = 255;
        for (int i = 0; i < 32 * 32; i++) {
            warm = byte_max(warm, c.climate[i].x);
            cold = byte_min(cold, c.climate[i].x);
        }
        const byte middle = c.climate[16 + 16 * 32].x;
        extreme_middles += c.land[16 + 16 * 32] < 170 && (middle < 64 || middle > 192);    // one up a mountain is cold
        plain += warm - cold < 100;
        warmest += warm / (255.0f * zox_tst_climate_seeds);
        coldest += cold / (255.0f * zox_tst_climate_seeds);
        for (int y = 0; y < 32; y++) {
            across += abs(c.climate[31 + y * 32].x - east.climate[y * 32].x) + abs(c.climate[31 + y * 32].y - east.climate[y * 32].y);
            inside += abs(c.climate[30 + y * 32].x - c.climate[31 + y * 32].x) + abs(c.climate[30 + y * 32].y - c.climate[31 + y * 32].y);
        }
    }
    zox_log("[tst] continent_climate warmest [%.2f] coldest [%.2f], steps over a line [%.1f] and by it [%.1f]", warmest, coldest,
        across / (zox_tst_climate_seeds * 32.0f), inside / (zox_tst_climate_seeds * 32.0f));
    zox_tst_check(!extreme_middles, "[%i] worlds' middles are hot or cold", extreme_middles);
    zox_tst_check(!plain, "[%i] continents are as warm all over", plain);
    zox_tst_check(across < inside * 1.3f, "climate steps [%.2f] times as much over the line between two", across / (float) inside);
    // the same place on low and high land, all of it as high so the rain is the same
    ContinentWindLands low, high;
    memset(&low, 130, sizeof(low));
    memset(&high, 230, sizeof(high));
    const int2 cell = { 16, 16 };
    zox_tst_check(continent_climate_at(666, int2_zero, cell, &high).x + 40 < continent_climate_at(666, int2_zero, cell, &low).x,
        "high land isn't colder");
    // the wind over sea all the way, then over land, flat or with a range in the middle of it
    byte coast[continent_rain_reach + 1], inland[continent_rain_reach + 1], behind[continent_rain_reach + 1];
    memset(coast, 40, sizeof(coast));
    memset(inland, 130, sizeof(inland));
    coast[continent_rain_reach] = 130;
    inland[0] = inland[1] = 40;
    memcpy(behind, inland, sizeof(inland));
    behind[continent_rain_reach / 2] = 200;
    behind[continent_rain_reach / 2 + 1] = 240;
    zox_log("[tst] continent_climate rain at the coast [%.2f] inland [%.2f] behind high land [%.2f]", zox_tst_rain(coast),
        zox_tst_rain(inland), zox_tst_rain(behind));
    zox_tst_check(zox_tst_rain(coast) > 0.75f, "a coast facing the wind isn't wet [%.2f]", zox_tst_rain(coast));
    zox_tst_check(zox_tst_rain(inland) < zox_tst_rain(coast) * 0.7f, "it is as wet inland [%.2f]", zox_tst_rain(inland));
    zox_tst_check(zox_tst_rain(behind) < zox_tst_rain(inland) * 0.6f, "it isn't dry behind high land [%.2f]", zox_tst_rain(behind));
    return 1;
}
