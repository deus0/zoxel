// debris: piles of dirt on the ground, light passing them
entity spawn_zoxel_block_debris(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "dirt", 0);
    const color fill = block_soil_color(world, realm, set_seed);
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, realm, "debris", block_graph_debris, fill, max_depth, seed);
    const entity e = spawn_realm_block_model(world, realm, seed, "debris", fill, 0, max_depth, model, model, direction_up);
    zox_set(e, BlockLightPass, { 1 });
    zox_link(world, e, BlockUniqueGraph, block_graph_debris);
    zox_setv(e, BlockUniqueColor, 0.3f);
    link_hit_sound(world, e, realm, &hit_sound_dirt);
    return e;
}
