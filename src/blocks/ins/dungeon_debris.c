// what falls off a dungeon's walls: small chunks of its stone on the floor, walked through
#define dungeon_debris_variants 6
entity spawn_zoxel_block_dungeon_debris(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "dungeon debris", 0);
    const color fill = dungeon_block_color(world, realm, seed_of(realm_seed, "dungeon wall", 0), (theme_pick) theme_pick_basalt, 1);
    entity first = 0;
    const entity models = spawn_model_variants(world, realm, "dungeon debris", block_graph_debris, fill, seed, dungeon_debris_variants, &first);
    const entity e = spawn_realm_block_model(world, realm, seed, "dungeon debris", fill, 0, block_model_depth(), models, first, direction_up);
    zox_setv(e, BlockLightPass, 1);
    zox_link(world, e, BlockUniqueGraph, block_graph_debris);
    zox_setv(e, BlockUniqueColor, 0.3f);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    return e;
}
