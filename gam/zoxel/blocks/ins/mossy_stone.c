// mossy stone, a biome's (not in terrain generation yet): stone, moss (the realm's grass, SecondaryColor) creeping
//  over its faces in patches
entity block_graph_mossy_stone = 0;

// stone's graph (layered, cracked into regions, lit from above), then the moss's shades in veins over its faces
entity spawn_block_graph_mossy_stone(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelShadesNode));
    block_graph_node(world, &last, zox_id(ModelVoronoiNode));
    block_graph_node(world, &last, zox_id(ModelNoiseNode));
    block_graph_node(world, &last, zox_id(ModelStrataNode));
    block_graph_node(world, &last, zox_id(ModelGrainNode));
    block_graph_node(world, &last, zox_id(ModelSunNode));
    const entity moss = block_graph_node(world, &last, zox_id(ModelShadesNode));
    zox_add(moss, ShadeSecondary);
    const entity veins = block_graph_node(world, &last, zox_id(ModelVeinsNode));
    zox_setv(veins, Count, 24);
    block_graph_node(world, &last, zox_id(ModelOutlineNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block mossy stone", first);
}

entity spawn_zoxel_block_mossy_stone(ecs* world, entity biome, entity realm, lint biome_seed) {
    const lint seed = seed_of(biome_seed, "mossy stone", 0);
    const color fill = biome_stone_color(world, realm, biome_seed);
    const color moss = vary_color(realm_color(world, realm, (theme_pick) theme_pick_grass), seed, 0.3f);
    const entity model = spawn_model_soil(world, "mossy stone", biome, seed, fill, 0, block_graph_mossy_stone);
    zox_setv(model, VRegions, 80);
    zox_setv(model, VoxColorRange, 0.15f);
    zox_setv(model, SecondaryColor, moss);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, biome, seed, "mossy stone", fill, model, 0);
    zox_setv(e, BlockCrumble, 15);
    link_hit_sound(world, e, biome, &hit_sound_stone);
    zox_setv(e, BlockHealth, ((float2) { 8, 12 }));
    return e;
}
