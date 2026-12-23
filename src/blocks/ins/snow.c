// snow, a realm's high ground's top (heights/sys/landfill.c, BlockSnow): soft drifts in the realm's near white, a
//  glint here and there; soft as sand
entity spawn_zoxel_block_snow(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "snow", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_snow), seed, 0.6f);
    const entity model = spawn_realm_model_motif(world, "snow", realm, seed, fill, &motifs_snow, motif_drifts);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "snow", fill, model, 0);
    zox_add(e, BlockSnow);
    zox_setv(e, BlockCrumble, 170);
    link_hit_sound(world, e, realm, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 2, 4 }));
    return e;
}
