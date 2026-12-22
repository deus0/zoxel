// slate, a realm's ground near stone: flakes in the realm's dark blue grey
//  (not in terrain generation yet)
entity spawn_zoxel_block_slate(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "slate", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_slate), seed, 0.2f);
    const entity model = spawn_realm_model_motif(world, "slate", realm, seed, fill, &motifs_stone, motif_flakes);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "slate", fill, model, 0);
    zox_setv(e, BlockCrumble, 110);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 5, 8 }));
    return e;
}
