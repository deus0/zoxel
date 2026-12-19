// bricks for homes, the realm's mortar between
entity spawn_zoxel_block_bricks(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "bricks", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_brick), seed, 0.3f);
    const color mortar = realm_color(world, realm, (theme_pick) theme_pick_mortar);
    // color bricks_color = color_grayscale(rand_range(50, 90));
    const entity model = spawn_model_bricks(world, realm, seed, fill, mortar);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "bricks", fill, model, 0);
    // entity e2 = spawn_block_bricks(world, e, "bricks", bricks_color, 232323);
    zox_add(e, BlockBricks);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_set(e, BlockHealth, { (float2) { 10, 16 } });
    return e;
}
