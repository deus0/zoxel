// loam, a realm's mid brown ground: cobbles in the realm's mid brown of the base's hue
//  (not in terrain generation yet)
entity spawn_zoxel_block_loam(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "loam", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_loam), seed, 0.2f);
    const entity model = spawn_realm_model_motif(world, "loam", realm, seed, fill, &motifs_soil, motif_cobbles);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "loam", fill, model, 0);
    zox_setv(e, BlockCrumble, 190);
    link_hit_sound(world, e, realm, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 1, 3 }));
    return e;
}
