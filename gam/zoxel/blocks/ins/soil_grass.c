// a biome's grass colour, the realm's grass varied by its seed: its grass block's and tall grass'
static inline color biome_grass_color(ecs* world, entity realm, lint biome_seed) {
    return vary_color(realm_color(world, realm, (theme_pick) theme_pick_grass), seed_of(biome_seed, "grass", 0), 0.4f);
}

// a grass block: grass over dirt
entity spawn_zoxel_block_soil_grass(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "grass", 0);
    const color fill = biome_grass_color(world, realm, biome_seed);
    const entity model = spawn_model_soil_grass(world, biome, seed, biome_dirt_color(world, realm, biome_seed), fill, 0.44f);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "soil_grass", fill, model, 0);
    zox_add(e, BlockSoilGrass);
    zox_setv(e, BlockCrumble, 70);
    link_hit_sound(world, e, biome, &hit_sound_dirt);
    zox_set(e, BlockHealth, { (float2) { 4, 8 } });
    return e;
}
