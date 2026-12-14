// a coin: a stackable item of a metal, its value level its ByteValue (1 the basest metal, more the finer: the coin's
//  worth, its clink's pitch), its model a coin of the metal (spawn_model_nodegraph_coin)
entity spawn_item_coin(ecs* world, entity realm, const char* name, entity model, byte depth, byte level) {
    const entity e = spawn_realm_item2(world, prefab_item_stackable, name);
    zox_add(e, ItemVox);
    zox_add(e, Coin);
    zox_setv(e, ByteValue, level);
    zox_set_link(world, e, ModelLink, model);
    zox_set_parent(world, e, realm);
    const entity texture = spawn_texture_from_vox(world, model, byte2_single(octree_size(depth)), direction_front);
    zox_set_parent(world, texture, realm);
    zox_link(world, e, TextureLink, texture);
    return e;
}
