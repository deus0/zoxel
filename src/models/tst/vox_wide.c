// tst: vox_wide, a vox wider than 128 voxels loads fully
//  - its size rounds up to 256, which a byte never counts to: the loop over it never ended
//  - run: bash bsh/tst.sh vox_wide
byte zox_tst_vox_wide_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_vox_wide_check(ecs* world) {
    const int3 size = { 130, 1, 1 };
    vox_file_chunk_child chunk = { 0 };
    chunk.size.xyz = size;
    chunk.xyzi.voxels = zox_malloc(size.x);
    memset(chunk.xyzi.voxels, 1, size.x);
    vox_file vox = { 0 };
    vox.pack.model_nums = 1;
    vox.chunks = &chunk;
    const entity holder = zox_new();
    zox_add(holder, ColorRGBs);
    zox_add(holder, VoxelNode);
    set_vox_file(world, holder, &vox, 0, 1);
    const byte depth = zox_getv(holder, NodeDepth);
    const VoxelNode* node = zox_get(holder, VoxelNode);
    zox_tst_check(node != NULL, "the wide vox has no VoxelNode");
    if (node != NULL) {
        byte3 p = { 0, 0, 0 };
        zox_tst_check(get_sub_node_voxel(node, &p, depth) != 0, "the first voxel is air");
        p.x = 129;
        zox_tst_check(get_sub_node_voxel(node, &p, depth) != 0, "the last voxel is air");
        p.x = 130;
        zox_tst_check(get_sub_node_voxel(node, &p, depth) == 0, "the voxel past the end is solid");
    }
    zox_free(chunk.xyzi.voxels);
}