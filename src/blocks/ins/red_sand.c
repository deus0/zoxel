// red sand, a realm's warm ground: zigzags in the realm's mid muted red-orange (Triadic, Mid, Muted)
//  (not in terrain generation yet)
entity spawn_zoxel_block_red_sand(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "red sand", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_red_sand), seed, 0.2f);
    const entity model = spawn_realm_model_motif(world, "red sand", realm, seed, fill, &motifs_sand, motif_zigzags);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "red sand", fill, model, 0);
    zox_setv(e, BlockCrumble, 180);
    link_hit_sound(world, e, realm, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 1, 3 }));
    return e;
}