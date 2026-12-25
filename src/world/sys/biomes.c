// A realm's biomes (GenerateBiomes), once its blocks are made and indexed: as many as its seed says, their climates spread
//  over all a world has. What grows on one and its hills by its climate (biomes/fun/generate.c), its ground, stone, sand, trees
//  and road picked from the realm's blocks (biomes/fun/pick.c), its sky a hue of the realm's theme far from its grass's
#define zoxel_biomes_min 12
#define zoxel_biomes_max 18
#define zoxel_sky_apart 70           // degrees of hue its sky is from its grass at least, if its theme has one

static void spawn_zoxel_biome(ecs* world, entity realm, lint realm_seed, const BlockLinks* blocks, BiomePicks* picks, BiomeLinks* biomes, int i) {
    // its seed its own, from the realm's and its place (seed_of, doc/engine/seeds.md)
    const lint seed = seed_of(realm_seed, "biome", i);
    char name[32];
    snprintf(name, sizeof(name), "biome %i", i + 1);
    const entity e = spawn_biome(world, prefab_biome, realm, name, seed);
    zox_set_parent(world, e, realm);
    const float2 climate = climate_spread(realm_seed, 49, i);
    biome_from_climate(world, e, climate, seed);
    const entity families[] = { zox_id(BlockSoil), zox_id(BlockStone), zox_id(BlockSand), zox_id(BlockWood), zox_id(BlockSnow),
        zox_id(BlockIce), zox_id(BlockRoad) };
    BlockLinks picked = { 0 };
    biome_pick_blocks(world, blocks, picks, climate, seed, families, sizeof(families) / sizeof(entity), &picked);
    zox_set_ptr(e, BlockLinks, picked);
    const entity grass = biome_picked(world, &picked, zox_id(BlockSoilGrass));
    color sky = color_white;
    for (int j = 0; j < 12; j++) {
        sky = realm_seeded_color(world, realm, (theme_pick) theme_pick_sky, seed_of(seed, "sky", j), 0, 0.4f);
        if (!grass || hue_apart(sky, zox_getv(grass, Color)) >= zoxel_sky_apart) {
            break;
        }
    }
    zox_setv(e, BiomeSkyColor, color_to_color_rgb(sky));
    dispose_BlockLinks(&picked);
    add_to_BiomeLinks(biomes, e);
}

void biomes_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    zox_sys_in(BlockLinks);
    zox_sys_out(BiomeLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        zox_sys_i(BlockLinks, blocks);
        zox_sys_o(BiomeLinks, biomes);
        generate_step_end(world, e, zox_id(GenerateBiomes), counter);
        if (biomes->length) {
            continue;
        }
        uint state = seed_stream((uint) seed->value, 47);
        const int count = seed_next_range(&state, zoxel_biomes_min, zoxel_biomes_max + 1);
        BiomePicks picks = { 0 };
        for (int j = 0; j < count; j++) {
            spawn_zoxel_biome(world, e, seed->value, blocks, &picks, biomes, j);
        }
        zox_logv("Realm [Biomes] [%i] spawned", biomes->length);
    }
    zox_sys_on_end();
} zoxd_system(biomes_realm_spawn_system);

// a realm starts generating (core Generating): its biomes are work to do
void realm_biomes_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateBiomes));
}
