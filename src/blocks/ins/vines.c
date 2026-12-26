// vines over walls, floors and ceilings, walked through: each its own growth, all of a realm's joining at their edges
//  (models/gen/creepers.c)
#define vines_variants 6

entity spawn_block_graph_vines(ecs* world, entity realm, int edges) {
    entity last = 0;
    const entity first = block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1 });
    const entity creepers = block_graph_node(world, &last, zox_id(ModelCreepersNode));
    spawn_node_model_input(world, creepers, zox_id(PinA), "edges", zox_id(IntValue), &edges);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, realm, "block vines", first);
}

entity spawn_zoxel_block_vines(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "vines", 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_plant), seed, 0.3f);
    entity first = 0;
    const entity graph = spawn_block_graph_vines(world, realm, seed);
    const entity models = spawn_model_variants(world, realm, "vines", graph, fill, seed,
        vines_variants, &first);
    const entity e = spawn_realm_block_model(world, realm, seed, "vines", fill, 0, block_model_depth(), models, first, direction_front);
    zox_add(e, BlockClinging);
    zox_add(e, BlockMounted);
    zox_link(world, e, BlockUniqueGraph, graph);
    zox_setv(e, BlockLightPass, 1);
    link_hit_sound(world, e, realm, &hit_sound_leaves);
    return e;
}
