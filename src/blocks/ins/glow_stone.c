// glow stone, on homes' roofs (towns/sys/walls.c): a warm light
entity spawn_zoxel_block_glow_stone(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "glow stone", 0);
    const color fill = realm_color(world, realm, (theme_pick) theme_pick_glow);
    const entity model = spawn_realm_model_motif(world, "glow stone", realm, seed, fill, &motifs_stone, motif_mosaic);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "glow stone", fill, model, 0);
    zox_add(e, BlockGlowStone);
    zox_setv(e, BlockGlow, 85);    // its faces 2x white (1 + 85 / 255 * 3): its pale stone past white (it blooms), its cracks show
    zox_setv(e, BlockLight, 230);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    return e;
}
