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

// One-based source indices for local feature prototypes, mapped into the output lattice.
static int* wfc_feature_prototypes(const wfc_patches* p, int3 size, int3 full) {
    if (!p->discovery.count) return NULL;
    int* map = calloc(int3_array_size(size), sizeof(*map));
    if (!map) return NULL;
    const int3 source = p->source_size;
    for (int i = 0; i < int3_array_size(source); i++) {
        const byte score = p->discovery.cells[i].score;
        if (!score) continue;
        int3 at = model_wfc_sample_position(i, source, full);
        if (at.x >= size.x) at.x = full.x - 1 - at.x;
        const int cell = int3_array_index2(at, size);
        if (!map[cell] || score > p->discovery.cells[map[cell] - 1].score) map[cell] = i + 1;
    }
    return map;
}

static float wfc_feature_bias(const wfc_patches* p, int patch, int prototype) {
    if (!prototype) return 1;
    const int i = prototype - 1;
    const int3 source = p->source_size;
    const int3 center = model_wfc_sample_position(i, source, source);
    const int3 corner = int3_add(center, p->offset);
    const byte* patch_voxels = p->voxels + patch * p->volume;
    if (patch_voxels[p->middle] != p->source[i]) return 1;
    int same_shape = 0, sample_index = 0;
    for (int z = 0; z < p->n.z; z++)
    for (int y = 0; y < p->n.y; y++)
    for (int x = 0; x < p->n.x; x++) {
        const byte original = wfc_get(p->source, source, corner.x + x, corner.y + y, corner.z + z);
        same_shape += (original != 0) == (patch_voxels[sample_index++] != 0);
    }
    const wfc_feature_settings settings = p->feature_settings;
    const float shape = (float) same_shape / p->volume;
    const float fidelity = (100 - settings.variation) * 0.01f;
    const float strength = settings.strength * p->discovery.cells[i].score * 0.001f;
    return 1 + strength * (0.4f + settings.anchor * 0.016f) * (0.5f + fidelity * shape * shape * 4);
}
