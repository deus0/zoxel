static byte* wfc_map_features(const wfc_patches* p, int3 size, int3 full, ushort rules) {
    const int cells = int3_array_size(size);
    // shaped: cells on the source's features (its rare voxels at their share of the box), collapsed first so a face
    //  is placed while all around it is still open (last, it was often left no room: a pengu lost its face 1 in 3)
    //  - each its feature's voxel, wanted there: every rare voxel of the source put on the cell it falls in, so a box
    //    smaller than the source (sampled, it skipped a one voxel eye) still has a cell for each, at any size
    byte* feature = calloc(cells, 1);
    for (int c = 0; c < cells && rules & wfc_rule_shaped; c++) {
        const int3 cell = { c % size.x, (c / size.x) % size.y, c / (size.x * size.y) };
        const byte voxel = wfc_source_at(p, cell, full, -1);
        feature[c] = p->rare[voxel] ? voxel : 0;
    }
    const int3 ss = p->source_size;
    for (int i = 0; i < ss.x * ss.y * ss.z && rules & wfc_rule_shaped; i++) {
        if (!p->rare[p->source[i]]) {
            continue;
        }
        int3 cell = { (int) ((i % ss.x + 0.5f) / ss.x * full.x), (int) (((i / ss.x) % ss.y + 0.5f) / ss.y * full.y),
            (int) ((i / (ss.x * ss.y) + 0.5f) / ss.z * full.z) };
        if (cell.x >= size.x) {
            cell.x = full.x - 1 - cell.x;   // mirrored: its made half's
        }
        if (cell.x >= 0 && cell.x < size.x && cell.y < size.y && cell.z < size.z) {
            feature[cell.x + cell.y * size.x + cell.z * size.x * size.y] = p->source[i];
        }
    }
    return feature;
}
