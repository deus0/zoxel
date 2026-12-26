// mossy stone, a realm's (not in terrain generation yet): stone, moss (the realm's grass, SecondaryColor) creeping
//  over its faces in patches
entity block_graph_mossy_stone = 0;

entity spawn_zoxel_block_mossy_stone(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "mossy stone", 0);
    const color fill = block_stone_color(world, realm, set_seed);
    const color moss = vary_color(realm_color(world, realm, (theme_pick) theme_pick_grass), seed, 0.3f);
    const entity model = spawn_model_soil(world, "mossy stone", realm, seed, fill, 0, block_graph_mossy_stone);
    zox_setv(model, VoxColorRange, 0.15f);
    zox_setv(model, SecondaryColor, moss);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "mossy stone", fill, model, 0);
    zox_setv(e, BlockCrumble, 15);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 8, 12 }));
    return e;
}
