// tst: biome_nearest, a climate's biome is the nearest of the realm's biome centers (fun/blend.c get_biome_index_at)
//  - each center itself gives its own index
//  - a point nearer one center gives that center's index
//  - a point as near to two centers gives the first
//  - run: bash bsh/tst.sh biome_nearest
static void zox_tst_biome_nearest_check(ecs* world) {
    (void) world;
    const BiomeClimates climates = { .count = 3, .centers = { { 0.2f, 0.2f }, { 0.8f, 0.2f }, { 0.5f, 0.9f } } };
    // each center itself gives its own index
    int own = 0;
    for (byte b = 0; b < climates.count; b++) {
        own += get_biome_index_at(&climates, climates.centers[b]) == b;
    }
    zox_tst_check(own == 3, "[%i] of 3 centers gave their own index", own);
    // a point nearer one center gives that center's index
    const byte first = get_biome_index_at(&climates, (float2) { 0.3f, 0.1f });
    const byte second = get_biome_index_at(&climates, (float2) { 0.9f, 0.3f });
    const byte third = get_biome_index_at(&climates, (float2) { 0.5f, 1.0f });
    zox_tst_check(first == 0, "0.3 0.1 gave biome [%i], expected 0", first);
    zox_tst_check(second == 1, "0.9 0.3 gave biome [%i], expected 1", second);
    zox_tst_check(third == 2, "0.5 1 gave biome [%i], expected 2", third);
    // as near to the first two centers: the first one wins
    const byte midway = get_biome_index_at(&climates, (float2) { 0.5f, 0.2f });
    zox_tst_check(midway == 0, "0.5 0.2 gave biome [%i], expected 0", midway);
}
