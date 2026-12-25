// tst: continent_area, a square of regions read at once (continent_area_read) says of each what it does read alone: its ground
//  and its climate, none of their continents made
//  - 6 seeds (their winds blow different ways), squares inside a continent, over the line of two and where four meet, one
//    region, and grounds alone
//  - run: bash bsh/tst.sh continent_area
byte zox_tst_continent_area_ready(ecs* world) {
    const struct { int2 first; int side; } areas[] = { { { -4, -4 }, 8 }, { { 12, -3 }, 9 }, { { 10, 11 }, 12 }, { { -17, -17 }, 1 }, { { -40, 9 }, 18 } };
    double alone = 0, together = 0;
    for (int seed = 1; seed <= 6; seed++) for (byte a = 0; a < 5; a++) {
        const int side = areas[a].side, count = side * side;
        byte2 grounds[count], climates[count], bare[count];
        double start = get_time_ms();
        continent_area_read(world, 0, seed, areas[a].first, side, grounds, climates);
        together += get_time_ms() - start;
        continent_area_read(world, 0, seed, areas[a].first, side, bare, NULL);
        int wrong = 0;
        start = get_time_ms();
        for (int i = 0; i < count; i++) {
            const int2 region = { areas[a].first.x + i % side, areas[a].first.y + i / side };
            const byte2 ground = continent_ground_read(world, 0, seed, region), climate = continent_climate_read(world, 0, seed, region);
            wrong += ground.x != grounds[i].x || ground.y != grounds[i].y || climate.x != climates[i].x || climate.y != climates[i].y ||
                ground.x != bare[i].x || ground.y != bare[i].y;
        }
        alone += get_time_ms() - start;
        zox_tst_check(!wrong, "seed [%i] area [%i] says something else of [%i] of its [%i] regions", seed, a, wrong, count);
    }
    zox_log("[tst] [metric] continent_area [%.1f]ms at once, [%.1f]ms one by one", together, alone);
    return 1;
}
