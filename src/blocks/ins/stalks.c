// stalks, a biome's flowers: the realm's plant colour, its petals' hue the realm's (the hue node,
//  models/sys/block_patterns.c)
entity spawn_zoxel_block_stalks(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "flowers", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_plant), seed, 0.4f);
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, biome, "stalks", block_graph_flowers, fill, max_depth, seed);
    zox_setv(model, SecondaryColor, vary_color(realm_color(world, realm, (theme_pick) theme_pick_petal), seed + 1, 0.4f));
    const entity e = spawn_realm_block_model(world, biome, seed, "stalks", fill, 0, max_depth, model, model, direction_front);
    zox_add(e, BlockFlower);
    link_hit_sound(world, e, biome, &hit_sound_leaves);
    zox_set(e, BlockLightPass, { 1 });
    zox_set(e, BlockSound, { 1 });
    return e;
}
