// A continent's climate, a cell a region: how warm it lies and how much rain reaches it, 0 to 255 each
//  - warm: a warm side and a cold side, half a wave a continent, so the next one mirrors it and they join. High land is colder
//  - rain: one wind over the whole world picks water up over the sea and drops it over land, the most where that rises: a coast
//      facing it is wet, land far in or behind high land dry
//  - by the cell's place in the world as its land is, the world's middle mild: a new game starts there
#define continent_rain_reach 12     // cells up the wind that count
static const float continent_warm_swing = 0.42f;    // either way from mild
static const float continent_climate_rough = 0.3f;  // what noise adds or takes, half of it either way
static const float continent_cold_height = 0.5f;    // colder at the highest land
static const float continent_rain_mild = 0.5f;      // what the wind carries before what counts
static const float continent_rain_sea = 0.3f;       // of what it still can hold, picked up over a cell of sea
static const float continent_rain_land = 0.06f;     // of what it holds, dropped over a cell of flat land
static const float continent_rain_rise = 1.5f;      // more of it over land rising the whole way

// cells the wind goes, one of 8 ways
static inline int2 continent_wind(uint world_seed) {
    static const int2 ways[] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
    return ways[seed_stream(world_seed, 5) % 8];
}

// 0 to 1: the wind's water as it comes to the last of these lands, the first the furthest up it
static float continent_rain(const byte* lands, byte count) {
    float held = continent_rain_mild;
    for (byte i = 0; i < count - 1; i++) {
        if (lands[i] <= continent_sea_level) {
            held += (1 - held) * continent_rain_sea;
            continue;
        }
        const float rise = i ? float_max(lands[i] - byte_max(lands[i - 1], continent_sea_level), 0) / 255.0f : 0;
        held -= held * float_min(continent_rain_land + rise * continent_rain_rise, 0.9f);
    }
    return held;
}

// the lands up the wind of a cell, the furthest first, its own last; then the same a cell to either side of it
typedef struct {
    byte lands[3][continent_rain_reach + 1];
} ContinentWindLands;

static inline int2 continent_wind_cell(int2 wind, int2 cell, byte line, byte i) {
    const int up = continent_rain_reach - i, side = line == 2 ? -1 : line;
    return (int2) { cell.x - wind.x * up - wind.y * side, cell.y - wind.y * up + wind.x * side };
}

static byte2 continent_climate_at(uint world_seed, int2 position, int2 cell, const ContinentWindLands* up) {
    const float2 place = { position.x * continent_dividor + cell.x + 0.5f, position.y * continent_dividor + cell.y + 0.5f };
    const float way = (seed_stream(world_seed, 6) % 360) * degreesToRadians, middle = continent_dividor / 2.0f;
    const float along = ((place.x - middle) * cosf(way) + (place.y - middle) * sinf(way)) / continent_dividor;
    const float high = float_max(up->lands[0][continent_rain_reach] - 130, 0) / 125.0f;
    const float warm = 0.5f + sinf(along * (float) M_PI) * continent_warm_swing - high * continent_cold_height +
        (continent_noise(place, 12, seed_stream(world_seed, 7), 3) - continent_noise(float2_single(middle), 12,
            seed_stream(world_seed, 7), 3)) * continent_climate_rough;     // none in the world's middle
    // it spreads as it blows: half its own line's, half those beside it, or land along the wind left dry streaks
    const byte count = continent_rain_reach + 1;
    const float rain = continent_rain(up->lands[0], count) / 2 + (continent_rain(up->lands[1], count) + continent_rain(up->lands[2], count)) / 4 +
        continent_noise(place, 12, seed_stream(world_seed, 8), 3) * continent_climate_rough;
    return (byte2) { (byte) (clampf(warm, 0, 1) * 255), (byte) (clampf(rain, 0, 1) * 255) };
}

// one cell's, its lands planned
static byte2 continent_climate_plan(const ContinentPlate* plates, byte count, uint world_seed, int2 position, int2 cell) {
    const int2 wind = continent_wind(world_seed);
    ContinentWindLands up;
    byte uplift;
    for (byte line = 0; line < 3; line++) for (byte i = 0; i <= continent_rain_reach; i++) {
        continent_land_at(plates, count, world_seed, position, continent_wind_cell(wind, cell, line, i), &up.lands[line][i], &uplift);
    }
    return continent_climate_at(world_seed, position, cell, &up);
}
