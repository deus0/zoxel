// peat, a biome's dark bog ground: sand's graph in the realm's very dark brown of the base's hue
//  (not in terrain generation yet)
entity spawn_zoxel_block_peat(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "peat", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_peat), seed, 0.2f);
    const entity model = spawn_model_soil(world, "peat", biome, seed, fill, 0.14f, block_graph_sand);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "peat", fill, model, 0);
    zox_setv(e, BlockCrumble, 210);
    link_hit_sound(world, e, biome, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 1, 2 }));
    return e;
}
