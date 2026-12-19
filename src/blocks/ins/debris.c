// debris: piles of dirt on the ground, light passing them
entity spawn_zoxel_block_debris(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "dirt", 0);
    const color fill = biome_dirt_color(world, realm, biome_seed);
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, biome, "debris", block_graph_debris, fill, max_depth, seed);
    const entity e = spawn_realm_block_model(world, biome, seed, "debris", fill, 0, max_depth, model, model, direction_up);
    zox_set(e, BlockLightPass, { 1 });
    link_hit_sound(world, e, biome, &hit_sound_dirt);
    return e;
}
