// slate, a biome's ground near stone: stone's graph in the realm's dark blue grey
//  (not in terrain generation yet)
entity spawn_zoxel_block_slate(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "slate", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_slate), seed, 0.2f);
    const entity model = spawn_model_stone(world, biome, seed, fill);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "slate", fill, model, 0);
    zox_setv(e, BlockCrumble, 110);
    link_hit_sound(world, e, biome, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 5, 8 }));
    return e;
}
