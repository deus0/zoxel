// A model bigger than a block (a bed: two blocks a side, a depth more, doc/plans/multi_block_vox.md)
//  - its depth: extra depths past a block's, at most a model's lods' last (vox_lods; a street lamp's at Block Res 5)
static inline byte block_furniture_depth(byte extra) {
    return block_model_depth() + extra < model_lods_max_length ? block_model_depth() + extra : model_lods_max_length - 1;
}

//  - how many depths past a block's it is
static inline byte block_model_extra_depth(ecs* world, entity model) {
    const byte depth = zox_valid(model) && zox_has(model, MaxRenderDepth) ? zox_getv(model, MaxRenderDepth) : 0;
    return depth > block_model_depth() ? depth - block_model_depth() : 0;
}

//  - its render depth: the chunk's shifted by its extra depths, so it keeps a block's detail (the same voxels a block)
static inline byte block_model_render_depth(ecs* world, entity model, byte render_depth) {
    return render_depth <= block_model_depth() ? render_depth + block_model_extra_depth(world, model) : render_depth;
}

// its scale: a mesh's voxels are its BlockScale (vox_model_scale) at any depth, its cube cube blocks a side (a bed's
//  2, a street lamp's 4): a block a cube's voxels over cube (Block Res 5 and 6 build models a depth finer, a street lamp
//  capped at the lods' last: its voxels bigger, not a smaller lamp); a vox file's (under block_model_depth) its own size
static inline float block_model_scale(ecs* world, entity model, float block, byte cube) {
    if (zox_getv(model, MaxRenderDepth) < block_model_depth() || !zox_has(model, BlockScale)) {
        return 1;
    }
    return block * cube / (octree_size(zox_getv(model, MaxRenderDepth)) * zox_getv(model, BlockScale));
}

entity spawn_block_vox_instanced(
    ecs* world,
    entity prefab,
    entity block,
    entity vox,
    byte block_index,
    byte render_depth,
    byte render_disabled,
    byte3 positionl,
    int3 positionv,
    float3 positionf,
    float block_scale,
    float4 rotation)
{
    if (!zox_valid(vox)) {
        zox_loge("Invalid Block [vox] at [%s] - block [%s] at [%i] Vox for [spawn_block_vox_instanced]",
            zox_getn(prefab),
            zox_getn(block),
            block_index);
        return 0;
    }
    // NOTE: Picks a random Model based on position seed
    // srand - pick the model randomly, off our position in world
    zox_srand(positionf.x * positionf.z * positionf.y);
    entity model = get_model_variant(world, vox, zox_rand());
    if (!zox_valid(model)) {
        zox_loge("Spawned BlockVoxInstance [%s::%lu] with Invalid Model [%lu] - block index [%i]",
            zox_get_name(prefab),
            prefab,
            vox,
            block_index);
        return 0;
    }
    if (!zox_has(model, MaxRenderDepth)) {
        zox_loge("Max Depth not on vox [%s]",
            zox_getn(model));
        return 0;
    }
    byte mdepth = zox_getv(model, MaxRenderDepth);
    const float scale = block_model_scale(world, model, block_scale, block_cube_blocks(world, block));
    // Spawn part
    zox_instance(prefab);
    zox_name("block_vox_instanced");
    zox_setv(e, BlockIndex, block_index);
    zox_setv(e, VoxelLocalPosition, positionl);
    zox_setv(e, BlockScale, scale);
    zox_set_link(world, e, ModelLink, model);
    zox_setv(e, MaxRenderDepth, mdepth);
    zox_setv(e, RenderDepth, block_model_render_depth(world, model, render_depth));
    zox_setv(e, RenderDepthDirty, zox_dirty_trigger);
    zox_set_tag(e, Invisible, render_disabled);
    zox_setv(e, Position3D, positionf);
    zox_setv(e, Scale1, scale);
    // turned (a bed facing its placer's way): its Rotation3D too, the ray turns into its frame by it
    if (!float4_equals(rotation, quaternion_identity)) {
        zox_setv(e, Rotation3D, rotation);
        zox_setv(e, TransformMatrix, float4x4_transform_scale(positionf, rotation, scale));
    } else {
        zox_setv(e, TransformMatrix, float4x4_position_scale(positionf, scale));
    }
    //zox_set(e, TransformMatrix, { float4x4_position(positionf) });
    // zox_set(e, TransformMatrix, { float4x4_transform_scale(positionf, quaternion_identity, 1) });
    // zox_set(e, TransformMatrix, { float4x4_transform(positionf, quaternion_identity) });
    return e;
}
