// a biome's dirt colour, the realm's soil varied by its seed: its dirt's, grass block's, debris' and decayed's
static inline color biome_dirt_color(ecs* world, entity realm, lint biome_seed) {
    return vary_color(realm_color(world, realm, (theme_pick) theme_pick_soil), seed_of(biome_seed, "dirt", 0), 0.4f);
}

// dirt, a biome's ground (heights/sys/landfill.c, BlockSoil)
entity spawn_zoxel_block_dirt(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "dirt", 0);
    const color fill = biome_dirt_color(world, realm, biome_seed);
    const entity model = spawn_model_soil(world, "dirt", biome, seed, fill, 0.44f, block_graph_soil);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "dirt", fill, model, 0);
    zox_add(e, BlockSoil);
    zox_setv(e, BlockCrumble, 70);  // of 255 cracked voxels fall away (sand most)
    link_hit_sound(world, e, biome, &hit_sound_dirt);
    zox_setv(e, BlockHealth, ((float2) { 3, 6 }));
    return e;
}
