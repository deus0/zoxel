// a door: 1 x 2 x 1 blocks, its graph the engine's (block_graph_door: vodes/doors swings it about its hinge), light
//  through it and walked through only while it's open
entity spawn_zoxel_block_door(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "furniture", 1);
    const color wood = vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.3f);
    const byte max_depth = block_furniture_depth(1);
    const entity model = spawn_model_lods_generated(world, realm, "door", block_graph_door, wood, max_depth, seed);
    set_block_picks(world, realm, model, block_graph_door, block_picks(furniture_picks));
    const entity e = spawn_realm_block_model(world, realm, seed, "door", wood, 1, max_depth, model, model, direction_front);
    zox_setv(e, BlockSize, ((int3) { 1, 2, 1 }));
    zox_add(e, BlockDoor);
    zox_setv(e, BlockLightPass, block_light_pass_open);
    zox_setv(e, BlockCollider, zox_block_open);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    return e;
}

// a door's filler: as the filler, but it stops light while its door's shut (block_filler_voxel picks it for blocks
//  passing light so)
entity spawn_zoxel_block_door_filler(ecs* world, entity realm) {
    SpawnBlock data = {
        .name = "door filler",
        .prefab = prefab_block_base,
        .model_type = zox_block_vox,
        .tag = zox_id(BlockFiller),
        .color = color_white,
    };
    const entity e = spawn_block_vox_meta(world, data);
    zox_setv(e, BlockLightPass, block_light_pass_open);
    zox_setv(e, BlockCollider, zox_block_open);
    zox_set_parent(world, e, realm);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    return e;
}
