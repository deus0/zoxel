// tst: region_settled, where a world's cities lie and how dangerous its land is, from its seed alone (fun/settled.c)
//  - 4 seeds, the regions round their middles: the middle a city, no two cities within city_apart, towns only beside a
//    city, none at sea
//  - danger none in a city, one past it in a town's, danger_wild and over in the wild
//  - run: bash bsh/tst.sh region_settled
#define zox_tst_settled_reach 5
#define zox_tst_settled_side (zox_tst_settled_reach * 2 + 1)
static byte zox_tst_region_settled_ready(ecs* world) {
    int counts[settled_city + 1] = { 0 };
    for (int seed = 1; seed <= 4; seed++) {
        byte settled[zox_tst_settled_side][zox_tst_settled_side], danger[zox_tst_settled_side][zox_tst_settled_side];
        for (int y = 0; y < zox_tst_settled_side; y++) for (int x = 0; x < zox_tst_settled_side; x++) {
            const int2 region = { x - zox_tst_settled_reach, y - zox_tst_settled_reach };
            settled[y][x] = region_settled_at(world, 0, seed, region, &danger[y][x]);
            counts[settled[y][x]]++;
            const byte sea = continent_land_read(world, 0, seed, region) < terrain_land_open_sea;
            zox_tst_check(!sea || settled[y][x] == settled_wild, "seed [%i] settles the sea at [%ix%i]", seed, region.x, region.y);
        }
        zox_tst_check(settled[zox_tst_settled_reach][zox_tst_settled_reach] == settled_city, "seed [%i] has no city in its middle", seed);
        for (int y = 0; y < zox_tst_settled_side; y++) for (int x = 0; x < zox_tst_settled_side; x++) {
            const byte here = settled[y][x];
            zox_tst_check(here == settled_wild ? danger[y][x] >= danger_wild : danger[y][x] == settled_city - here,
                "seed [%i] region [%ix%i] settled [%i] has danger [%i]", seed, x, y, here, danger[y][x]);
            int beside = 0, round = 0;
            for (int by = int_max(y - city_apart, 0); by <= int_min(y + city_apart, zox_tst_settled_side - 1); by++)
            for (int bx = int_max(x - city_apart, 0); bx <= int_min(x + city_apart, zox_tst_settled_side - 1); bx++) {
                const byte city = settled[by][bx] == settled_city;
                round += city;
                beside += city && abs(bx - x) <= 1 && abs(by - y) <= 1;
            }
            const byte edge = !x || !y || x == zox_tst_settled_side - 1 || y == zox_tst_settled_side - 1;
            zox_tst_check(here != settled_city || round == 1, "seed [%i] has [%i] cities by [%ix%i]", seed, round, x, y);
            zox_tst_check(here != settled_town || edge || beside, "seed [%i] has a town's region [%ix%i] by no city", seed, x, y);
        }
    }
    zox_log("[tst] region_settled regions wild [%i] villages [%i] towns [%i] cities [%i]", counts[settled_wild],
        counts[settled_village], counts[settled_town], counts[settled_city]);
    zox_tst_check(counts[settled_wild] && counts[settled_village] && counts[settled_town], "a kind of region never comes up");
    return 1;
}
