// snow, a biome's high ground's top (heights/sys/landfill.c, BlockSnow): sand's graph in the realm's near white, its
//  ramp short (VoxColorRange) so it's brighter, little speckle, no pebbles (VoxPebbles); soft as sand
entity spawn_zoxel_block_snow(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "snow", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_snow), seed, 0.2f);
    const entity model = spawn_model_soil(world, "snow", biome, seed, fill, 0.14f, block_graph_sand);
    zox_setv(model, VoxColorRange, 0.08f);
    zox_setv(model, VoxPebbles, 0);   // no grey stones in it
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "snow", fill, model, 0);
    zox_add(e, BlockSnow);
    zox_setv(e, BlockCrumble, 170);
    link_hit_sound(world, e, biome, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 2, 4 }));
    return e;
}
