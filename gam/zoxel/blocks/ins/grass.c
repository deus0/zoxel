// tall grass: a model group of variants, each its own seed and a little mutated colour, grass greyed by stone
entity spawn_zoxel_block_grass(ecs* world, entity biome, entity realm, lint biome_seed) {
    const byte max_depth = block_model_depth();
    const color weed = color_mix(biome_grass_color(world, realm, biome_seed), biome_stone_color(world, realm, biome_seed), 0.8f);
    const byte mutation = 15;
    const entity group = zox_ins(world, prefab_model_group);
    zox_set_unique_name(group, "model_group_grass");
    zox_setv(group, MaxRenderDepth, max_depth);
    zox_set_parent(world, group, biome);
    entity texture_vox = 0;
    for (int j = 0; j < grass_variants; j++) {
        const lint variant_seed = seed_of(biome_seed, "grass variant", j);
        srand(variant_seed);
        const entity model = spawn_model_grass(world, variant_seed, max_depth, color_mutate(weed, mutation));
        zox_set_parent(world, model, group);
        texture_vox = j ? texture_vox : model;
    }
    const entity e = spawn_realm_block_model(world, biome, seed_of(biome_seed, "grass", 0), "grass", weed, 0, max_depth,
        group, texture_vox, direction_front);
    zox_add(e, BlockGrass);
    link_hit_sound(world, e, biome, &hit_sound_leaves);
    zox_setv(e, BlockLightPass, 1);
    zox_setv(e, BlockSound, 1);
    return e;
}
