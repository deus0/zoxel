// decayed: a crumbling block of dirt (block_graph_noisey)
entity spawn_zoxel_block_decayed(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "dirt", 0);
    const color fill = block_soil_color(world, realm, set_seed);
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, realm, "decayed", block_graph_noisey, fill, max_depth, seed);
    const entity e = spawn_realm_block_model(world, realm, seed, "decayed", fill, 1, max_depth, model, model, direction_front);
    link_hit_sound(world, e, realm, &hit_sound_dirt);
    return e;
}
