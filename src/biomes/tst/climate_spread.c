// tst: climate_spread, the climate a seed spreads over its places (fun/generate.c climate_spread)
//  - 16 places of 5 seeds land between 0 and 1 on both axes
//  - the same seed gives the same climate twice
//  - no two places of one seed share a climate
//  - all four quarters of the square hold at least one of a seed's places
//  - run: bash bsh/tst.sh climate_spread
static void zox_tst_climate_spread_check(ecs* world) {
    (void) world;
    int out_of_range = 0, not_repeated = 0, shared = 0, empty_quarters = 0;
    for (lint seed = 1; seed <= 5; seed++) {
        float2 places[16];
        for (int i = 0; i < 16; i++) {
            places[i] = climate_unit(climate_spread(seed, 1, i));
        }
        // both axes of every place land between 0 and 1
        for (int i = 0; i < 16; i++) {
            out_of_range += places[i].x < 0 || places[i].x > 1 || places[i].y < 0 || places[i].y > 1;
        }
        // the same seed gives the same climate twice
        for (int i = 0; i < 16; i++) {
            const float2 again = climate_unit(climate_spread(seed, 1, i));
            not_repeated += again.x != places[i].x || again.y != places[i].y;
        }
        // no two places of one seed share a climate
        int pair_shared = 0;
        for (int a = 0; a < 16; a++) {
            for (int b = a + 1; b < 16; b++) {
                pair_shared += places[a].x == places[b].x && places[a].y == places[b].y;
            }
        }
        shared += pair_shared;
        // all four quarters of the square hold at least one place
        int quarters[4] = { 0, 0, 0, 0 };
        for (int i = 0; i < 16; i++) {
            quarters[(places[i].x >= 0.5f ? 2 : 0) + (places[i].y >= 0.5f ? 1 : 0)]++;
        }
        for (int q = 0; q < 4; q++) {
            empty_quarters += !quarters[q];
        }
    }
    zox_tst_check(!out_of_range, "[%i] of 80 places left 0 to 1 on an axis", out_of_range);
    zox_tst_check(!not_repeated, "[%i] of 80 places came back another climate the second time", not_repeated);
    zox_tst_check(!shared, "[%i] pairs of places of one seed share a climate", shared);
    zox_tst_check(!empty_quarters, "[%i] of the 20 quarters held no place", empty_quarters);
}