static void wfc_build_compatibility(wfc_patches* p) {
    // slabs: the voxels two patches share when one is a step along the axis from the other
    const int slab_table_size = wfc_table_size(p->count * 2);
    int* table = malloc(sizeof(int) * slab_table_size);
    byte* keys = malloc(p->volume * p->count * 2);
    byte slab[wfc_n_max * wfc_n_max * wfc_n_max];
    for (int axis = 0; axis < 3; axis++) {
        const int side = axis == 0 ? p->n.x : axis == 1 ? p->n.y : p->n.z;
        const int slab_length = p->volume / side * (side - 1);
        memset(table, -1, sizeof(int) * slab_table_size);
        p->slabs[axis] = 0;
        p->slab_lo[axis] = malloc(sizeof(int) * p->count);
        p->slab_hi[axis] = malloc(sizeof(int) * p->count);
        for (int k = 0; k < p->count; k++) {
            for (byte upper = 0; upper < 2; upper++) {
                int length = 0;
                for (int i = 0; i < p->volume; i++) {
                    const int at = wfc_axis(p, i, axis);
                    if (upper ? at >= 1 : at <= side - 2) {
                        slab[length++] = p->voxels[k * p->volume + i];
                    }
                }
                const int id = wfc_intern(table, slab_table_size, keys, &p->slabs[axis], slab, slab_length);
                (upper ? p->slab_hi : p->slab_lo)[axis][k] = id;
            }
        }
        p->with_lo[axis] = calloc((size_t) p->slabs[axis] * p->words, sizeof(uint64_t));
        p->with_hi[axis] = calloc((size_t) p->slabs[axis] * p->words, sizeof(uint64_t));
        for (int k = 0; k < p->count; k++) {
            p->with_lo[axis][p->slab_lo[axis][k] * p->words + k / 64] |= 1ull << (k % 64);
            p->with_hi[axis][p->slab_hi[axis][k] * p->words + k / 64] |= 1ull << (k % 64);
        }
    }
    free(table);
    free(keys);
}
