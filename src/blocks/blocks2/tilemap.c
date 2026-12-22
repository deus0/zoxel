// TilemapUVs stores one atlas origin per BlockIndex. Negative origins are unassigned.
entity spawn_tilemap2(ecs* world, entity realm) {
    entity textures[256];
    int count = 0;
    iter children = zox_children(world, realm);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity block = children.entities[i];
            if (zox_has(block, Block2)) {
                const entity texture = zox_get_child_by_id(world, block, zox_id(Texture));
                if (texture && count < 256) {
                    textures[count++] = texture;
                }
            }
        }
    }
    if (!count) {
        return 0;
    }
    zox_instance(prefab_tilemap);
    zox_set_unique_name(e, "tilemap2");
    zox_set_parent(world, e, realm);
    zox_add(e, Tilemap2);
    for (int i = 0; i < count; i++) {
        zox_link(world, e, TilemapTextureLinks, textures[i]);
    }
    const int length = next_power_of_two_root(count);
    zox_setv(e, TilemapSize, int2_single(length));
    generate_begin(world, e, zox_id(GenerateTilemap));
    return e;
}

void tilemap2_uv_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TilemapSize);
    zox_sys_out(TilemapUVs);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TilemapSize, size);
        zox_sys_o(TilemapUVs, uvs);
        resize_TilemapUVs(uvs, 256);
        for (int slot = 0; slot < uvs->length; slot++) {
            uvs->value[slot] = (float2) { -1, -1 };
        }
        for (uint slot = 0;; slot++) {
            const entity texture = zox_get_link_index(world, e, TilemapTextureLinks, slot);
            if (!texture) {
                break;
            }
            const entity block = get_block_link(world, texture);
            const BlockIndex* index = block ? zox_get(block, BlockIndex) : NULL;
            if (index && index->value) {
                uvs->value[index->value] = (float2) {
                    (float) (slot % size->value.x) / size->value.x,
                    (float) (slot / size->value.x) / size->value.y
                };
            }
        }
        generate_end(world, e, zox_id(GenerateTilemapUVs));
    }
    zox_sys_on_end();
} zoxd_system(tilemap2_uv_system);
