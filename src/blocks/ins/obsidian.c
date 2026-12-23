// the bottom of the realm: stone no one breaks
entity spawn_zoxel_block_obsidian(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "obsidian", 0);
    const color fill = realm_color(world, realm, (theme_pick) theme_pick_obsidian);
    // color obsidian_color = color_grayscale(rand_range(15, 35));
    // entity e2 = spawn_block_stone(world, e, 226661, "obsidian", obsidian_color);
    const entity model = spawn_realm_model_motif(world, "obsidian", realm, seed, fill, &motifs_stone, motif_crystals);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "obsidian", fill, model, 0);
    zox_add(e, BlockObsidian);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_add(e, BlockInvinsible);
    return e;
}
