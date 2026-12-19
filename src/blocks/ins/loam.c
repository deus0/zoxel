// loam, a biome's mid brown ground: sand's graph in the realm's mid brown of the base's hue
//  (not in terrain generation yet)
entity spawn_zoxel_block_loam(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "loam", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_loam), seed, 0.2f);
    const entity model = spawn_model_soil(world, "loam", biome, seed, fill, 0.14f, block_graph_sand);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "loam", fill, model, 0);
    zox_setv(e, BlockCrumble, 190);
    link_hit_sound(world, e, biome, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 1, 3 }));
    return e;
}
