// basalt, a biome's ground between clay and stone: stone's graph in the realm's near-black grey
//  (not in terrain generation yet)
entity spawn_zoxel_block_basalt(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "basalt", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_basalt), seed, 0.2f);
    const entity model = spawn_model_soil(world, "basalt", biome, seed, fill, 0.14f, block_graph_stone);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "basalt", fill, model, 0);
    zox_setv(e, BlockCrumble, 40);
    link_hit_sound(world, e, biome, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 8, 14 }));
    return e;
}