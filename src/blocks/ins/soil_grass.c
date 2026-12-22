// a ground's grass colour, another hue than its soil's: its grass block's, tall grass' and stalks'
static inline color block_grass_color(ecs* world, entity realm, lint set_seed, const theme_pick pick) {
    return realm_seeded_color(world, realm, pick, seed_of(set_seed, "grass", 0), seeded_harmony(world, seed_of(set_seed, "dirt", 0), 0), 0.4f);
}

// a grass block: grass over dirt
entity spawn_zoxel_block_soil_grass(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "grass", 0);
    const color fill = block_grass_color(world, realm, set_seed, (theme_pick) theme_pick_grass);
    const entity model = spawn_model_soil_grass(world, realm, seed, block_soil_color(world, realm, set_seed), fill, 0.44f);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "soil_grass", fill, model, 0);
    zox_add(e, BlockSoilGrass);
    zox_setv(e, BlockCrumble, 70);
    link_hit_sound(world, e, realm, &hit_sound_dirt);
    zox_set(e, BlockHealth, { (float2) { 4, 8 } });
    return e;
}
