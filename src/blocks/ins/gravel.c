// gravel, a biome's ground between dirt and stone: sand's graph in the realm's grey-brown, muted
//  as stone (not in terrain generation yet)
entity spawn_zoxel_block_gravel(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "gravel", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_gravel), seed, 0.2f);
    const entity model = spawn_model_soil(world, "gravel", biome, seed, fill, 0.14f, block_graph_sand);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "gravel", fill, model, 0);
    zox_setv(e, BlockCrumble, 170);
    link_hit_sound(world, e, biome, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 2, 4 }));
    return e;
}
