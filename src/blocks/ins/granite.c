// granite, a biome's ground near stone: stone's graph in the realm's pale cool grey, its ramp wide (VoxColorRange)
//  for its speckle
//  (not in terrain generation yet)
entity spawn_zoxel_block_granite(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "granite", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_granite), seed, 0.2f);
    const entity model = spawn_model_stone(world, biome, seed, fill);
    zox_setv(model, VoxColorRange, 0.3f);   // speckled: stone's twice
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "granite", fill, model, 0);
    zox_setv(e, BlockCrumble, 110);
    link_hit_sound(world, e, biome, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 5, 8 }));
    return e;
}