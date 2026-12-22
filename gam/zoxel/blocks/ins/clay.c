// clay, a realm's ground between dirt and stone: scales in the realm's muted mid, a hue near the base's
//  (not in terrain generation yet)
entity spawn_zoxel_block_clay(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "clay", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_clay), seed, 0.2f);
    const entity model = spawn_realm_model_motif(world, "clay", realm, seed, fill, &motifs_soil, motif_scales);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "clay", fill, model, 0);
    zox_setv(e, BlockCrumble, 120);
    link_hit_sound(world, e, realm, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 3, 6 }));
    return e;
}