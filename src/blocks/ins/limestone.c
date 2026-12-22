// limestone, a realm's ground near stone: slabs in the realm's pale cream grey
//  (not in terrain generation yet)
entity spawn_zoxel_block_limestone(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "limestone", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_limestone), seed, 0.2f);
    const entity model = spawn_realm_model_motif(world, "limestone", realm, seed, fill, &motifs_stone, motif_slabs);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "limestone", fill, model, 0);
    zox_setv(e, BlockCrumble, 100);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 4, 7 }));
    return e;
}