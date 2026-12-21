// An asymmetric model catches swaps and flips in MagicaVoxel's coordinate system.
static byte vox_export_ready(ecs* world) {
    (void) world;
    return 1;
}

static void vox_export_check(ecs* world) {
    (void) world;
    const int3 size = { 7, 5, 3 };
    const int3 first = { 1, 4, 0 }, second = { 6, 2, 2 };
    VoxelNode root;
    create_VoxelNode(&root);
    set_VoxelNode(&root, 3, (byte3) { first.x, first.y, first.z }, 1);
    set_VoxelNode(&root, 3, (byte3) { second.x, second.y, second.z }, 2);
    color_rgb colors[] = { { 64, 17, 241 }, { 142, 232, 71 } };
    const ColorRGBs palette = { .length = 2, .value = colors };
    const char* path = zox_tst_path("asymmetric.vox");
    const byte saved = write_vox(path, &root, &palette, 3, size);
    collapse_VoxelNode(&root);
    zox_tst_check(saved, "the voxel fixture failed to export");
    if (!saved) {
        return;
    }
    vox_file imported = { 0 };
    const byte loaded = read_vox(path, &imported) == EXIT_SUCCESS;
    zox_tst_check(loaded && imported.pack.model_nums == 1, "the exported file did not import as one model");
    if (!loaded) {
        return;
    }
    const vox_file_chunk_child* model = &imported.chunks[0];
    zox_tst_check(int3_equals(model->size.xyz, size), "the round trip swapped model dimensions");
    if (int3_equals(model->size.xyz, size)) {
        const byte* voxels = model->xyzi.voxels;
        int occupied = 0;
        for (int i = 0; i < int3_array_size(size); i++) {
            occupied += voxels[i] != 0;
        }
        zox_tst_check(occupied == 2 && voxels[int3_array_index(first, size)] == 1 &&
            voxels[int3_array_index(second, size)] == 2, "the round trip changed voxel occupancy or indices");
    }
    zox_tst_check(imported.palette.values_length == 256 &&
        !memcmp(imported.palette.values_rgb, colors, sizeof(colors)), "the round trip changed the palette");
    dispose_vox_file(&imported);
}
