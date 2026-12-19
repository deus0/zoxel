// sand, a biome's shores (heights/sys/landfill.c, BlockSand): soft, most of its cracked voxels fall away
entity spawn_zoxel_block_sand(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "sand", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_sand), seed, 0.4f);
    const entity model = spawn_model_soil(world, "sand", biome, seed, fill, 0.14f, block_graph_sand);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "sand", fill, model, 0);
    zox_add(e, BlockSand);
    zox_setv(e, BlockCrumble, 170);
    link_hit_sound(world, e, biome, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 2, 4 }));
    return e;
}
