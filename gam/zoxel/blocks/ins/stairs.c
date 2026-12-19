// a home's stairs, walked up (zox_block_stairs); its graph the engine's (block_graph_stairs)
entity spawn_zoxel_block_stairs(ecs* world, entity realm, lint realm_seed) {
    const entity e = spawn_home_block(world, realm, home_block_seed(realm_seed, 2), "stairs", block_graph_stairs,
        home_wood_color(world, realm, realm_seed), zox_id(BlockStairs), block_picks(furniture_picks));
    zox_setv(e, BlockCollider, zox_block_stairs);
    return e;
}
