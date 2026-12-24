// a realm's item of a model (a coin, a sword): its voxels drawn held or dropped (ItemVox), its icon the model's front
entity spawn_item_model(ecs* world, entity prefab, entity realm, const char* name, entity model, byte depth) {
    const entity e = spawn_realm_item2(world, prefab, name);
    zox_add(e, ItemVox);
    zox_setv(e, MaxRenderDepth, depth);     // worn, its voxels at it (a sword on the back, parts combine)
    zox_set_link(world, e, ModelLink, model);
    zox_set_parent(world, e, realm);
    zox_set_persistent_name(world, e, name);   // saved inventories name it by its path (saves)
    const entity texture = spawn_texture_from_vox(world, model, byte2_single(octree_size(depth)), direction_front);
    zox_set_parent(world, texture, realm);
    zox_link(world, e, TextureLink, texture);
    return e;
}

// a coin: a stackable item of a metal, its value level its ByteValue (1 the basest metal, more the finer: the coin's
//  worth, its clink's pitch), its model a coin of the metal (spawn_model_nodegraph_coin)
entity spawn_item_coin(ecs* world, entity realm, const char* name, entity model, byte depth, byte level) {
    const entity e = spawn_item_model(world, prefab_item_stackable, realm, name, model,
        small_model_icon_depth(depth));
    zox_add(e, Coin);
    zox_setv(e, ByteValue, level);
    return e;
}
