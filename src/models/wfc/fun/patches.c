static int wfc_sample_capacity(int3 size) {
    return (size.x + 2) * (size.y + 2) * (size.z + 2);
}

// the source's n x n x n patches, placed on every voxel of it and the air shell around it
//  - flip_x (mirrored models): its x flipped too, each patch's mirror image at its mirrored place: a feature on one
//    side only (a mark on a cheek) then fits the made half, which is mirrored; without, it fit no cell there
static wfc_patches wfc_patches_learn(const wfc_sample* samples, int sample_count, int3 n, byte flip_x, byte guide_rules) {
    const byte* source = samples[0].grid;
    const int3 size = samples[0].size;
    n = (int3) { int_max(2, int_min(n.x, wfc_n_max)), int_max(2, int_min(n.y, wfc_n_max)), int_max(2, int_min(n.z, wfc_n_max)) };
    wfc_patches p = { .source = source, .source_size = size, .n = n, .volume = n.x * n.y * n.z };
    p.offset = (int3) { -(n.x - 1) / 2, -(n.y - 1) / 2, -(n.z - 1) / 2 };
    p.middle = -p.offset.x - p.offset.y * n.x - p.offset.z * n.x * n.y;
    p.floor_y = size.y;
    int voxel_counts[256] = { 0 };
    int solid = 0;
    for (int i = 0; i < size.x * size.y * size.z; i++) {
        if (source[i]) {
            p.floor_y = int_min(p.floor_y, (i / size.x) % size.y);
            voxel_counts[source[i]]++;
            solid++;
        }
    }
    p.preserve_accents = guide_rules & wfc_guide_accents;
    p.constrain_volume = (guide_rules & wfc_guide_volume) != 0;
    if (sample_count > 1) {
        p.geometry[0] = samples[1];
        p.geometry_count = 1;
        if (!p.preserve_accents) {
            p.geometry[1] = samples[2];
            p.geometry_count = 2;
        }
    }
    p.blend_pin[0] = p.blend_pin[1] = -1;
    if (p.geometry_count == 2 && !flip_x) {
        // Keep one representative material from each half where the exemplars disagree.
        int distance[2] = { INT_MAX, INT_MAX };
        for (int i = 0; i < int3_array_size(size); i++) {
            if (!source[i] || p.geometry[0].grid[i] == p.geometry[1].grid[i]) {
                continue;
            }
            const int exemplar = p.geometry[1].grid[i] == source[i];
            if (p.geometry[exemplar].grid[i] != source[i]) {
                continue;
            }
            const int centre_distance = abs(2 * (i % size.x) + 1 - size.x) +
                abs(2 * ((i / size.x) % size.y) + 1 - size.y) + abs(2 * (i / (size.x * size.y)) + 1 - size.z);
            if (centre_distance < distance[exemplar]) {
                p.blend_pin[exemplar] = i;
                distance[exemplar] = centre_distance;
            }
        }
    }
    for (int v = 1; v < 256; v++) {
        if (voxel_counts[v] > voxel_counts[p.base]) {
            p.base = v;
        }
        p.rare[v] = voxel_counts[v] && voxel_counts[v] * 10 < solid;
    }
    int most = 0;
    for (int i = 0; i < sample_count; i++) {
        most += wfc_sample_capacity(samples[i].size);
    }
    most *= flip_x ? 2 : 1;
    const int table_size = wfc_table_size(most);
    int* table = malloc(sizeof(int) * table_size);
    memset(table, -1, sizeof(int) * table_size);
    p.voxels = malloc(p.volume * most);
    int* counts = calloc(most, sizeof(int));
    p.floor = calloc(most, 1);
    p.place = malloc(sizeof(float) * 6 * most);
    byte patch[wfc_n_max * wfc_n_max * wfc_n_max];
    for (int sample = 0; sample < sample_count; sample++) {
        const int3 sample_size = samples[sample].size;
        // cells from the shell below to the shell above: a patch on each reaches the source
        for (byte flip = 0; flip <= flip_x; flip++)
        for (int cz = -1; cz <= sample_size.z; cz++)
        for (int cy = -1; cy <= sample_size.y; cy++)
        for (int cx = -1; cx <= sample_size.x; cx++) {
            for (int i = 0; i < p.volume; i++) {
                const int x = cx + wfc_axis(&p, i, 0) + p.offset.x;
                patch[i] = wfc_get(samples[sample].grid, sample_size, flip ? sample_size.x - 1 - x : x, cy + wfc_axis(&p, i, 1) + p.offset.y,
                    cz + wfc_axis(&p, i, 2) + p.offset.z);
            }
            const int id = wfc_intern(table, table_size, p.voxels, &p.count, patch, p.volume);
            const float share[3] = {
                (cx + 0.5f) / sample_size.x,
                (cy + 0.5f) / sample_size.y,
                (cz + 0.5f) / sample_size.z };
            float* place = p.place + id * 6;
            for (int axis = 0; axis < 3; axis++) {
                place[axis] = counts[id] ? fminf(place[axis], share[axis]) : share[axis];
                place[axis + 3] = counts[id] ? fmaxf(place[axis + 3], share[axis]) : share[axis];
            }
            counts[id]++;
            if (sample == 0 && cy == p.floor_y) {
                p.floor[id] = 1;
            }
        }
    }
    free(table);
    p.words = (p.count + 63) / 64;
    p.weights = malloc(sizeof(float) * p.count);
    for (int i = 0; i < p.count; i++) {
        p.weights[i] = sqrtf((float) counts[i]);   // damped, or air (most of a box) drowns the rest
    }
    free(counts);
    wfc_build_compatibility(&p);
    return p;
}

#ifdef zox_tests
static wfc_patches wfc_patches_make(const byte* source, int3 size, int3 n, byte flip_x) {
    const wfc_sample sample = { source, size };
    return wfc_patches_learn(&sample, 1, n, flip_x, 0);
}

#endif

static void wfc_patches_dispose(wfc_patches* p) {
    free(p->voxels);
    free(p->weights);
    free(p->floor);
    free(p->place);
    for (int axis = 0; axis < 3; axis++) {
        free(p->slab_lo[axis]);
        free(p->slab_hi[axis]);
        free(p->with_lo[axis]);
        free(p->with_hi[axis]);
    }
}
