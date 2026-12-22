// leaves, a tree's canopy: a dark noisy shade of the realm's plant colour (its seed from wood's, so the other blocks'
//  seeds stay as they were)
entity spawn_zoxel_block_leaves(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "wood", 0) + 7771;
    // another hue than its wood's: mixing grass with wood (across the wheel) greyed it
    const color fill = realm_seeded_color(world, realm, (theme_pick) theme_pick_plant, seed,
        seeded_harmony(world, seed_of(set_seed, "wood", 0), 0), 0.4f);
    const entity model = spawn_model_soil(world, "leaves", realm, seed, fill, 0.6f, block_graph_leaves);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "leaves", fill, model, 0);
    zox_add(e, BlockLeaves);
    zox_setv(e, BlockCrumble, 110);
    link_hit_sound(world, e, realm, &hit_sound_leaves);
    zox_setv(e, BlockHealth, ((float2) { 1, 2 }));
    return e;
}
