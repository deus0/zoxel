// a stone's colour: near grey, tinted by a hue of the realm's
static inline color block_stone_color(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "stone", 0);
    return color_mix(realm_color(world, realm, (theme_pick) theme_pick_stone),
        realm_seeded_color(world, realm, (theme_pick) theme_pick_soil, seed, 0, 0.6f), 0.5f);
}

// stone, under a realm's ground and its high ground's top (heights/sys/landfill.c, BlockStone)
entity spawn_zoxel_block_stone(ecs* world, entity realm, lint set_seed, byte motif) {
    const lint seed = seed_of(set_seed, "stone", 0);
    const color fill = block_stone_color(world, realm, set_seed);
    const entity model = spawn_realm_model_motif(world, "stone", realm, seed, fill, &motifs_stone, motif);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "stone", fill, model, 0);
    zox_add(e, BlockStone);
    zox_setv(e, BlockCrumble, 15);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 8, 12 }));
    return e;
}
