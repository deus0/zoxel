// stalks, a realm's flowers: the realm's plant colour, its petals' hue the realm's (the hue node,
//  models/sys/block_patterns.c)
entity spawn_zoxel_block_stalks(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "flowers", 0);
    const color fill = block_grass_color(world, realm, set_seed, (theme_pick) theme_pick_plant);
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, realm, "stalks", block_graph_flowers, fill, max_depth, seed);
    zox_setv(model, SecondaryColor, realm_seeded_color(world, realm, (theme_pick) theme_pick_petal, seed + 1, 0, 0.4f));
    const entity e = spawn_realm_block_model(world, realm, seed, "stalks", fill, 0, max_depth, model, model, direction_front);
    zox_add(e, BlockFlower);
    zox_link(world, e, BlockUniqueGraph, block_graph_flowers);
    zox_setv(e, BlockUniqueColor, 0.3f);
    link_hit_sound(world, e, realm, &hit_sound_leaves);
    zox_set(e, BlockLightPass, { 1 });
    zox_set(e, BlockSound, { 1 });
    return e;
}
