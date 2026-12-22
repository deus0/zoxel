// A biome from its climate: what grows on it, how bare and how hilly it is
//  - climates spread over all a world has, as even as points can be for any count of them (the plastic number's sequence),
//    from the seed
//  - green where it's warm and wet enough, bare where it's dry or frozen. The seed moves each a little, so two alike differ
static inline float2 climate_spread(lint seed, uint salt, int i) {
    uint state = seed_stream((uint) seed, salt);
    const float x = seed_next_range(&state, 0, 1000) / 1000.0f + i * 0.7548777f;
    const float y = seed_next_range(&state, 0, 1000) / 1000.0f + i * 0.5698403f;
    // not its very ends: few places are
    return climate_real((float2) { 0.06f + 0.88f * (x - floorf(x)), 0.06f + 0.88f * (y - floorf(y)) });
}

// 0 to 1: how well plants do, best at 25 degrees, none under -10 or bone dry
static inline float climate_growth(float2 climate) {
    const float warm = clampf(1 - fabsf(climate.x - 25) / 35, 0, 1);
    return clampf(warm * (0.15f + 1.2f * climate.y / 100), 0, 1);
}

static inline float seed_next_around(uint* state, float value, float share) {
    return value * (1 + share * (seed_next_range(state, 0, 2001) / 1000.0f - 1));
}

static inline void biome_from_climate(ecs* world, entity e, float2 climate, lint seed) {
    uint state = seed_stream((uint) seed, 43);
    const float growth = climate_growth(climate);
    const float bare = clampf(seed_next_around(&state, 0.75f * powf(1 - growth, 2), 0.3f), 0.02f, 0.8f);
    // the rest of its ground between tall grass, flowers and short grass
    const float weeds = (1 - bare) * clampf(seed_next_around(&state, 0.1f + 0.35f * growth, 0.5f), 0, 0.6f);
    const float flowers = (1 - bare) * clampf(seed_next_around(&state, 0.12f * growth, 0.9f), 0, 0.25f);
    zox_setv(e, BiomeClimate, climate);
    zox_setv(e, DirtChance, bare);
    zox_setv(e, WeedsChance, weeds);
    zox_setv(e, FlowerChance, flowers);
    zox_setv(e, GrassChance, (1 - bare - weeds - flowers) * 0.95f);
    zox_setv(e, TreeChance, clampf(seed_next_around(&state, 0.9f * growth, 0.6f), 0, 0.9f));
    zox_setv(e, BiomeHeightFrequency, seed_next_range(&state, 50, 260) / 1000.0f);
}
