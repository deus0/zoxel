// is any of a realm's biomes still making its blocks (its core Generate, blocks/sys/biome.c)
static inline byte realm_biomes_generating(ecs* world, const BiomeLinks* biomes) {
    for (int i = 0; i < biomes->length; i++) {
        if (zox_valid(biomes->value[i]) && zox_has(biomes->value[i], Generate)) {
            return 1;
        }
    }
    return 0;
}

// A realm's biomes (GenerateBiomes): spawned once, then the step kept till each has made its blocks (over frames), so
//  what waits on it (block items) finds them all
void biomes_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    zox_sys_out(BiomeLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        zox_sys_o(BiomeLinks, biomes);
        if (biomes->length) {
            if (!realm_biomes_generating(world, biomes)) {
                generate_step_end(world, e, zox_id(GenerateBiomes), counter);
            }
            continue;
        }
        // each biome's seed its own, from the realm's and its role (seed_of, doc/engine/seeds.md)
        {
            lint biome_seed = seed_of(seed->value, "grasslands", 0);
            entity e2 = spawn_biome(
                world,
                prefab_biome,
                e,
                "grasslands",
                biome_seed);
            zox_set_parent(world, e2, e);
            add_to_BiomeLinks(biomes, e2);
            // ground cover shares (the rest is grass) and a tree's chance a cell (vegetation/fun)
            zox_set(e2, DirtChance, { 0.02f });
            zox_set(e2, GrassChance, { 0.53f });
            zox_set(e2, WeedsChance, { 0.30f });
            zox_set(e2, FlowerChance, { 0.10f });
            zox_set(e2, TreeChance, { 0.45f });
            zox_set(e2, BiomeHeightFrequency, { 0.13f });
            zox_setv(e2, BiomeClimate, ((float2) { 0.45f, 0.5f }));
        }
        {
            lint biome_seed = seed_of(seed->value, "desert", 0);
            entity e2 = spawn_biome(
                world,
                prefab_biome,
                e,
                "desert",
                biome_seed);
            zox_set_parent(world, e2, e);
            add_to_BiomeLinks(biomes, e2);
            zox_set(e2, DirtChance, { 0.70f });
            zox_set(e2, GrassChance, { 0.20f });
            zox_set(e2, WeedsChance, { 0.06f });
            zox_set(e2, FlowerChance, { 0.01f });
            zox_set(e2, TreeChance, { 0.04f });
            zox_set(e2, BiomeHeightFrequency, { 0.07f });
            zox_setv(e2, BiomeClimate, ((float2) { 0.8f, 0.25f }));
        }
        {
            lint biome_seed = seed_of(seed->value, "jungle", 0);
            entity e2 = spawn_biome(
                world,
                prefab_biome,
                e,
                "jungle",
                biome_seed);
            zox_set_parent(world, e2, e);
            add_to_BiomeLinks(biomes, e2);
            zox_set(e2, DirtChance, { 0.02f });
            zox_set(e2, GrassChance, { 0.40f });
            zox_set(e2, WeedsChance, { 0.40f });
            zox_set(e2, FlowerChance, { 0.14f });
            zox_set(e2, TreeChance, { 0.85f });
            zox_set(e2, BiomeHeightFrequency, { 0.369f });
            zox_setv(e2, BiomeClimate, ((float2) { 0.75f, 0.8f }));
        }
        zox_logv("Realm [Biomes] [%i] spawned", biomes->length);
    }
    zox_sys_on_end();
} zoxd_system(biomes_realm_spawn_system);

// a realm starts generating (core Generating): its biomes are work to do
void realm_biomes_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateBiomes));
}
