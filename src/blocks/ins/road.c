// road, cobbles between towns' homes
entity spawn_zoxel_block_road(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "road", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_road), seed, 0.4f);
    const entity model = spawn_model_road(world, realm, seed, fill);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "road", fill, model, 0);
    zox_add(e, BlockRoad);
    zox_setv(e, BlockCrumble, 40);
    link_hit_sound(world, e, realm, &hit_sound_road);
    zox_set(e, BlockHealth, { (float2) { 6, 10 } });
    return e;
}
