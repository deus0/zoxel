// decayed: a crumbling block of dirt (block_graph_noisey)
entity spawn_zoxel_block_decayed(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "dirt", 0);
    const color fill = biome_dirt_color(world, realm, biome_seed);
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, biome, "decayed", block_graph_noisey, fill, max_depth, seed);
    const entity e = spawn_realm_block_model(world, biome, seed, "decayed", fill, 1, max_depth, model, model, direction_front);
    link_hit_sound(world, e, biome, &hit_sound_dirt);
    return e;
}
