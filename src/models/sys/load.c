void vox_file_load_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FolderPath);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(FolderPath, path);
        const entity model = zox_get_link(world, e, AssetLink);
        vox_file data = { 0 };
        if (zox_valid(model) && read_vox(path->value, &data) != EXIT_FAILURE && data.chunks) {
            const byte made_depth = read_vox_import_depth(path->value);
            if (made_depth && made_depth < vox_import_depth) {
                scale_vox_file(&data, powers_of_two[vox_import_depth - made_depth]);
            }
            set_vox_file(world, model, &data, 0, vox_model_scale);
            VoxelNode* voxels = zox_getm(model, VoxelNode);
            optimize_reduce_VoxelNode(voxels);
            iter children = zox_children(world, model);
            while (zox_children_next(children)) {
                for (int j = 0; j < children.count; j++) {
                    zox_add(children.entities[j], BuildMesh);
                }
            }
        }
        dispose_vox_file(&data);
        file_loaded(world, e);
    }
    zox_sys_on_end();
} zoxd_system(vox_file_load_system);
