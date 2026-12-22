// wood, a tree's trunk
entity spawn_zoxel_block_wood(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "wood", 0);
    const color fill = realm_seeded_color(world, realm, (theme_pick) theme_pick_wood, seed, 0, 0.4f);
    const entity model = spawn_model_wood(world, realm, seed, fill);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "wood", fill, model, 0);
    zox_add(e, BlockWood);
    zox_setv(e, BlockCrumble, 35);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    zox_setv(e, BlockHealth, ((float2) { 4, 8 }));
    return e;
}
