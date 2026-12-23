// mossy stone, a realm's (not in terrain generation yet): stone, moss (the realm's grass, SecondaryColor) creeping
//  over its faces in patches
entity block_graph_mossy_stone = 0;

// stone's slabs (motifs_stone), then the moss's shades in veins over its faces
entity spawn_block_graph_mossy_stone(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelMotifNode));
    byte glow;
    BlockMotif slabs = block_motif(&motifs_stone, motif_slabs, 1, &glow);
    slabs.second = slabs.third = 0;     // its other colour is the moss
    zox_setv(first, NodeMotif, slabs);
    const entity moss = block_graph_node(world, &last, zox_id(ModelShadesNode));
    zox_add(moss, ShadeSecondary);
    const entity veins = block_graph_node(world, &last, zox_id(ModelVeinsNode));
    zox_setv(veins, Count, 24);
    block_graph_node(world, &last, zox_id(ModelOutlineNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block mossy stone", first);
}

entity spawn_zoxel_block_mossy_stone(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "mossy stone", 0);
    const color fill = block_stone_color(world, realm, set_seed);
    const color moss = vary_color(realm_color(world, realm, (theme_pick) theme_pick_grass), seed, 0.3f);
    const entity model = spawn_model_soil(world, "mossy stone", realm, seed, fill, 0, block_graph_mossy_stone);
    zox_setv(model, VoxColorRange, 0.15f);
    zox_setv(model, SecondaryColor, moss);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, "mossy stone", fill, model, 0);
    zox_setv(e, BlockCrumble, 15);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 8, 12 }));
    return e;
}
