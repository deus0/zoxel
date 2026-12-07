entity get_item_block_texture(
    ecs* world,
    entity block)
{
    byte target_direction = direction_down;
    entity pickup_texture = 0;
    if (zox_valid(block) &&
        !zox_disable_textured_items)
    {
        iter it2 = zox_children(world, block);
        while (zox_children_next(it2)) {
            for (int k = 0; k < it2.count; k++) {
                entity texture = it2.entities[k];
                if (!zox_has(texture, Texture)) {
                    continue;
                }
                if (!zox_has(texture, ChildIndex)) {
                    pickup_texture = texture;
                    continue;
                }
                if (zox_getv(texture, ChildIndex) == target_direction) {
                    pickup_texture = texture;
                }
            }
            if (!zox_valid(pickup_texture)) {
                pickup_texture = zox_get_link(world, block, TextureLink);
            }
        }
    }
    return pickup_texture;
}

entity spawn_item_mesh(
    ecs* world,
    entity parent,
    entity meta,
    float scale)
{
    const float size = scale;
    entity mesh;
    if (zox_has(meta, ItemVox)) {
        mesh = spawn_item_vox_mesh(world, meta);
        if (mesh) {
            scale = item_mesh_scale(world, meta, scale);
        } else {
            mesh = spawn_cube(
                world,
                prefab_cube,
                float3_zero,
                1);
        }
    } else {
        entity block = zox_get_link(world, meta, BlockLink);
        entity texture = get_item_block_texture(world, block);
        if (block && texture) {
            mesh = spawn_cube_textured(
                world,
                prefab_cube_textured,
                texture,
                float3_zero,
                1);
        } else {
            mesh = spawn_cube(
                world,
                prefab_cube,
                float3_zero,
                1);
        }
    }
    if (mesh) {
        zox_set_parent(world, mesh, parent);
        zox_setv(mesh, LocalPosition3D, item_mesh_offset(world, meta, size));
        zox_setv(mesh, LocalScale1, scale);
        zox_setv(mesh, Scale1, 1);
    } else {
        zox_loge("ItemVox mesh didn't spawn [%s]",
            zox_getn(meta));
    }
    return mesh;
}
