// sand, a realm's shores (heights/sys/landfill.c, BlockSand): soft, most of its cracked voxels fall away
entity spawn_zoxel_block_sand(ecs* world, entity realm, lint set_seed, byte motif) {
    const lint seed = seed_of(set_seed, "sand", 0);
    const color fill = realm_seeded_color(world, realm, (theme_pick) theme_pick_sand, seed, 0, 0.4f);
    const entity model = spawn_realm_model_motif(world, "sand", realm, seed, fill, &motifs_sand, motif);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "sand", fill, model, 0);
    zox_add(e, BlockSand);
    zox_setv(e, BlockCrumble, 170);
    link_hit_sound(world, e, realm, &hit_sound_sand);
    zox_setv(e, BlockHealth, ((float2) { 2, 4 }));
    return e;
}
