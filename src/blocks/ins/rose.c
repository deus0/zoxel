// a rose for gardens, from its file (res: flower.vox), 0 without it
entity spawn_zoxel_block_rose(ecs* world, entity realm) {
    const entity model = string_hashmap_get(files_hashmap_voxes, new_string_data("flower"));
    if (!model) {
        return 0;
    }
    const entity e = spawn_realm_block_model(world, realm, 123361, "rose", color_red, 0, block_depth, model, model,
        direction_up);
    zox_setv(e, BlockLightPass, 1);
    link_hit_sound(world, e, realm, &hit_sound_leaves);
    return e;
}
