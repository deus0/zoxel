// peat, a realm's dark bog ground: scales in the realm's very dark brown of the base's hue
//  (not in terrain generation yet)
entity spawn_zoxel_block_peat(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "peat", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_peat), seed, 0.2f);
    const entity model = spawn_realm_model_motif(world, "peat", realm, seed, fill, &motifs_soil, motif_scales);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "peat", fill, model, 0);
    zox_setv(e, BlockCrumble, 210);
    link_hit_sound(world, e, realm, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 1, 2 }));
    return e;
}
