// granite, a realm's ground near stone: crystals in the realm's pale cool grey
//  (not in terrain generation yet)
entity spawn_zoxel_block_granite(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "granite", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_granite), seed, 0.2f);
    const entity model = spawn_realm_model_motif(world, "granite", realm, seed, fill, &motifs_stone, motif_crystals);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "granite", fill, model, 0);
    zox_setv(e, BlockCrumble, 110);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 5, 8 }));
    return e;
}