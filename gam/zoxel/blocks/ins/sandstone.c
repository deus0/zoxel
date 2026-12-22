// sandstone, a realm's ground near stone: slabs in the realm's pale warm yellow
//  (not in terrain generation yet)
entity spawn_zoxel_block_sandstone(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "sandstone", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_sandstone), seed, 0.2f);
    const entity model = spawn_realm_model_motif(world, "sandstone", realm, seed, fill, &motifs_stone, motif_slabs);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "sandstone", fill, model, 0);
    zox_setv(e, BlockCrumble, 90);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 4, 8 }));
    return e;
}
