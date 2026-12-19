// a biome's stone colour: near grey, tinted a little by the realm's base (its soil) so each realm's stone differs
static inline color biome_stone_color(ecs* world, entity realm, lint biome_seed) {
    const color grey = realm_color(world, realm, (theme_pick) theme_pick_stone);
    return vary_color(color_mix(grey, realm_color(world, realm, (theme_pick) theme_pick_soil), 0.3f),
        seed_of(biome_seed, "stone", 0), 0.4f);
}

// stone, under a biome's ground and its high ground's top (heights/sys/landfill.c, BlockStone)
entity spawn_zoxel_block_stone(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "stone", 0);
    const color fill = biome_stone_color(world, realm, biome_seed);
    const entity model = spawn_model_stone(world, biome, seed, fill);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "stone", fill, model, 0);
    zox_add(e, BlockStone);
    zox_setv(e, BlockCrumble, 15);
    link_hit_sound(world, e, biome, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 8, 12 }));
    return e;
}
