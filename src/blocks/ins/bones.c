// what's left of adventurers on a dungeon's floor, walked through: a skull, a few bones (parts/ins/remains.c)
#define remains_variants 4

static entity spawn_zoxel_block_remains(ecs* world, entity realm, lint realm_seed, const char* name, entity graph) {
    const lint seed = seed_of(realm_seed, name, 0);
    const color fill = vary_color(realm_color(world, realm, (theme_pick) theme_pick_bone), seed, 0.2f);
    entity first = 0;
    const entity models = spawn_model_variants(world, realm, name, graph, fill, seed, remains_variants, &first);
    const entity e = spawn_realm_block_model(world, realm, seed, name, fill, 0, block_model_depth(), models, first, direction_up);
    zox_setv(e, BlockLightPass, 1);
    zox_link(world, e, BlockUniqueGraph, graph);
    zox_setv(e, BlockUniqueColor, 0.15f);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    return e;
}

entity spawn_zoxel_block_skull(ecs* world, entity realm, lint realm_seed) {
    return spawn_zoxel_block_remains(world, realm, realm_seed, "skull", spawn_block_graph_skull(world, realm));
}

entity spawn_zoxel_block_bones(ecs* world, entity realm, lint realm_seed) {
    return spawn_zoxel_block_remains(world, realm, realm_seed, "bones", spawn_block_graph_bones(world, realm));
}
