// clay, a biome's ground between dirt and stone: sand's graph in the realm's muted mid, a hue near the base's
//  (not in terrain generation yet)
entity spawn_zoxel_block_clay(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "clay", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_clay), seed, 0.2f);
    const entity model = spawn_model_soil(world, "clay", biome, seed, fill, 0.14f, block_graph_sand);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "clay", fill, model, 0);
    zox_setv(e, BlockCrumble, 120);
    link_hit_sound(world, e, biome, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 3, 6 }));
    return e;
}