// How settled a region is (RegionSettled) and how dangerous (RegionDanger), from what its continent gives it: people live
//  where it's mild and wet, by the sea or beside high ground for its mines, off the mountains themselves
//  - a city's region is the best of those city_apart each way, if it's good enough. Towns lie round a city's, villages
//    past them, the rest is wild with a lone village now and then
//  - from the seed and the regions' places alone, any region's can be asked before it's made
//  - the world's middle is always good: a new game starts by a city
//  - danger: none round a city, some past its villages, the most where nobody could live. Monsters are that many levels over
//    their kind's (npcs/sys/spawn.c)
#define settled_wild 0
#define settled_village 1
#define settled_town 2
#define settled_city 3
#define city_apart 2                // regions each way with no other city
#define city_least 0.32f            // how good a city's region is at least
#define settled_reach 2             // regions from a city's its villages lie
#define settled_mines_uplift (continent_uplift_still + mountain_range_closing * 127)   // plates close here, a range rises
#define danger_wild 4               // at least, past the villages
#define danger_harsh 5              // more where nobody could live
#define settled_around (settled_reach + city_apart)    // regions each way that say how settled one is
#define settled_side (settled_around * 2 + 1)

// how good a region is to live in, 0 to 1, under 0 at sea
//  - grounds: its own in a square of them, `side` a row, those beside it there too; its climate
static float region_living(lint seed, int2 region, const byte2* grounds, int side, byte2 climate) {
    const byte2 ground = grounds[0];
    if (ground.x < terrain_land_open_sea) {
        return -1;
    }
    const float warm = climate.x / 255.0f, wet = climate.y / 255.0f;
    const float mild = clampf(1.3f - fabsf(warm - 0.55f) * 3, 0, 1), green = clampf((wet - 0.15f) * 3, 0, 1);
    byte coast = 0, mines = 0;
    for (byte i = 0; i < 4; i++) {
        const byte2 beside = grounds[(i == 0) - (i == 1) + ((i == 2) - (i == 3)) * side];
        coast |= beside.x <= continent_sea_level;
        mines |= beside.y >= settled_mines_uplift;
    }
    const float high = clampf((ground.x - 150) / 80.0f, 0, 1) + clampf((ground.y - continent_uplift_still - 20) / 60.0f, 0, 1);
    const float dry = clampf((ground.x - continent_sea_level) / 34.0f, 0, 1);     // lower land is ponds, no room for a city
    const float chance = (position_seed2(seed + 6151, region) % 1000) / 1000.0f;
    const float middle = 1 - sqrtf(region.x * region.x + region.y * region.y) / 2;
    return float_max(clampf(mild * (0.35f + 0.65f * green) * 0.65f + coast * 0.2f + mines * 0.2f + chance * 0.25f - high * 0.3f, 0, 1), middle) * dry;
}

// how good each region of a square is to live in, `side` a row, its first the lowest corner
static void regions_living(ecs* world, entity terrain, lint seed, int2 first, int side, float* living) {
    const int wide = side + 2;      // and those beside it
    byte2 grounds[wide * wide], climates[wide * wide];
    continent_area_read(world, terrain, seed, int2_sub(first, int2_one), wide, grounds, climates);
    for (int i = 0; i < side * side; i++) {
        const int at = i % side + 1 + (i / side + 1) * wide;
        living[i] = region_living(seed, (int2) { first.x + i % side, first.y + i / side }, &grounds[at], wide, climates[at]);
    }
}

// how settled the region at x, y of such a square is, settled_around or more in from its edges. Not asked of one at sea
static byte region_settled_in(const float* living, int side, int2 at) {
    byte settled = settled_wild;
    for (int y = -settled_reach; y <= settled_reach; y++)
    for (int x = -settled_reach; x <= settled_reach; x++) {
        const int middle = (at.y + y) * side + at.x + x;
        byte city = living[middle] >= city_least;
        for (int by = -city_apart; by <= city_apart; by++)
        for (int bx = -city_apart; bx <= city_apart; bx++) {
            city &= living[middle + by * side + bx] <= living[middle];
        }
        if (city) {
            const int off = int_max(abs(x), abs(y));
            settled = byte_max(settled, off == 0 ? settled_city : off == 1 ? settled_town : settled_village);
        }
    }
    return settled;
}

static byte region_settled_at(ecs* world, entity terrain, lint seed, int2 region, byte* danger) {
    *danger = danger_wild;
    if (continent_land_read(world, terrain, seed, region) < terrain_land_open_sea) {
        return settled_wild;
    }
    float living[settled_side * settled_side];
    regions_living(world, terrain, seed, int2_sub(region, int2_single(settled_around)), settled_side, living);
    const byte settled = region_settled_in(living, settled_side, int2_single(settled_around));
    const float here = living[settled_around * settled_side + settled_around];
    *danger = settled == settled_wild ? danger_wild + (byte) (danger_harsh * (1 - clampf(here, 0, 1)) + 0.5f) : settled_city - settled;
    return settled;
}
