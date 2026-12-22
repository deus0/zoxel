// a ground's soil colour: its dirt's, grass block's, debris' and decayed's
static inline color block_soil_color(ecs* world, entity realm, lint set_seed) {
    return realm_seeded_color(world, realm, (theme_pick) theme_pick_soil, seed_of(set_seed, "dirt", 0), 0, 0.4f);
}

// dirt, a ground's soil (heights/sys/landfill.c, BlockSoil)
entity spawn_zoxel_block_dirt(ecs* world, entity realm, lint set_seed, byte motif) {
    const lint seed = seed_of(set_seed, "dirt", 0);
    const color fill = block_soil_color(world, realm, set_seed);
    const entity model = spawn_realm_model_motif(world, "dirt", realm, seed, fill, &motifs_soil, motif);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "dirt", fill, model, 0);
    zox_add(e, BlockSoil);
    zox_setv(e, BlockCrumble, 70);  // of 255 cracked voxels fall away (sand most)
    link_hit_sound(world, e, realm, &hit_sound_dirt);
    zox_setv(e, BlockHealth, ((float2) { 3, 6 }));
    return e;
}
