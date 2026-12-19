// a gravity cube: a right click switches it on or off (ActiveOctree), on it pulls round it its way
//  (src/terrains/voxel/gravity)
//  - its models a blueprint seeded by the realm (models/ins/block_blueprint.c), cyberpunk: two VoxAnimations played on
//    each placed one (a block vox, ModelAnimated), off (lights chasing round) and on (its ActiveModelLink, a rune
//    lit too)
entity spawn_zoxel_block_gravity_cube(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "gravity cube", 0);
    const color fill = realm_color(world, realm, (theme_pick) theme_pick_magic);
    const entity graph = spawn_model_nodegraph_gravity_cube(world, realm);
    const byte depth = block_model_depth();
    const entity2 off = spawn_blueprint_animation(world, realm, graph, seed, "gravity cube off", depth, gravity_cube_frames,
        gravity_cube_fps, 0);
    const entity2 on = spawn_blueprint_animation(world, realm, graph, seed, "gravity cube on", depth, gravity_cube_frames,
        gravity_cube_fps, 1);
    const entity e = spawn_realm_block_model(world, realm, seed, "gravity cube", fill, 1, depth, off.x, off.y,
        direction_front);
    zox_set_link(world, e, ActiveModelLink, on.x);
    zox_add(e, ModelAnimated);
    zox_add(e, BlockGravity);
    zox_add(e, BlockPointed);   // pulls the way its placer looked, any of 6
    link_hit_sound(world, e, realm, &hit_sound_stone);
    return e;
}
