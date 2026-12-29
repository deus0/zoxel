// a lamp on a home's table, it gives off light; its graph the engine's (block_graph_table_lamp)
entity spawn_zoxel_block_table_lamp(ecs* world, entity realm, lint realm_seed) {
    const entity e = spawn_home_block(world, realm, home_block_seed(realm_seed, 1), "table lamp", block_graph_table_lamp,
        realm_color(world, realm, (theme_pick) theme_pick_metal), zox_id(BlockTableLamp), block_picks(lamp_picks));
    zox_setv(e, BlockLight, 250);
    zox_add(e, BlockDecor);
    return e;
}
