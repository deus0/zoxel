// limestone, a biome's ground near stone: stone's graph in the realm's pale cream grey
//  (not in terrain generation yet)
entity spawn_zoxel_block_limestone(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "limestone", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_limestone), seed, 0.2f);
    const entity model = spawn_model_stone(world, biome, seed, fill);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "limestone", fill, model, 0);
    zox_setv(e, BlockCrumble, 100);
    link_hit_sound(world, e, biome, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 4, 7 }));
    return e;
}