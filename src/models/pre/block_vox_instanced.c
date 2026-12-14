entity spawn_prefab_block_vox_instanced(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("block_vox_instanced");
    zox_add(e, DisableParentTransform);
    // add block stuff onto our vox instanced
    zox_setv(e, BlockIndex, 0);
    // its voxel in the chunk, and how lit it is there (vodes3 updates it when the chunk's lights change)
    zox_setv(e, VoxelLocalPosition, byte3_zero);
    zox_setv(e, Brightness, 1);
    zox_setv(e, BlockBrightness, 0);
    zox_setv(e, Color, color_green);
    zox_setv(e, RenderDepthDirty, zox_dirty_trigger);
    // spawned hidden (streamed in, or placed: a chunk saved and loaded again places its blocks as edits), faded in
    //  (mesh_fade_system)
    zox_setv(e, MeshFade, 1);
    zox_add(e, MeshFading);
    // testing
    // prefab_add_cube_lines(world, e, color_white, 0);
    return e;
}
