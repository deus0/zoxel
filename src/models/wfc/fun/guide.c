// A painted surface detail follows the nearest silhouette face. Protruding details retain their projection.
static void model_wfc_accent(wfc_sample shape, wfc_sample detail, int3 donor, int3 cell, byte* guide,
    byte base, const int* counts, byte surface_only)
{
    const byte voxel = wfc_get(detail.grid, detail.size, donor.x, donor.y, donor.z);
    if (!voxel || voxel == base) {
        return;
    }
    const int extent[] = { shape.size.x, shape.size.y, shape.size.z };
    const int detail_extent[] = { detail.size.x, detail.size.y, detail.size.z };
    const int d[] = { donor.x, donor.y, donor.z };
    const int pos[] = { cell.x, cell.y, cell.z };
    int axis = 0, direction = 1;
    float closest = 1;
    for (int a = 0; a < 3; a++) {
        const int high = detail_extent[a] - 1 - d[a];
        const float edge = (int_min(d[a], high) + 0.5f) / detail_extent[a];
        if (edge < closest) {
            closest = edge;
            axis = a;
            direction = d[a] < high ? -1 : 1;
        }
    }
    const int3 inward = { donor.x - (axis == 0) * direction, donor.y - (axis == 1) * direction,
        donor.z - (axis == 2) * direction };
    const int stride[] = { 1, shape.size.x, shape.size.x * shape.size.y };
    int at = cell.x + cell.y * stride[1] + cell.z * stride[2];
    const int step = direction * stride[axis];
    if (surface_only || wfc_get(detail.grid, detail.size, inward.x, inward.y, inward.z) == base) {
        // Start at the outside of the box and use the first solid voxel on the ray, if any.
        const int edge = direction > 0 ? extent[axis] - 1 : 0;
        int ray = at + (edge - pos[axis]) * stride[axis];
        byte hit = 0;
        for (int i = 0; i < extent[axis]; i++, ray -= step) {
            if (shape.grid[ray]) {
                at = ray;
                hit = 1;
                break;
            }
        }
        if (surface_only && !hit) {
            return;
        }
    }
    if (!guide[at] || !counts[guide[at]] || counts[voxel] <= counts[guide[at]]) {
        guide[at] = voxel;
    }
}

static int3 model_wfc_sample_position(int index, int3 from, int3 to) {
    return (int3) {
        (2 * (index % from.x) + 1) * to.x / (2 * from.x),
        (2 * ((index / from.x) % from.y) + 1) * to.y / (2 * from.y),
        (2 * (index / (from.x * from.y)) + 1) * to.z / (2 * from.z),
    };
}

static byte* model_wfc_guide(wfc_sample shape, wfc_sample detail) {
    const int cells = int3_array_size(shape.size);
    const int detail_cells = int3_array_size(detail.size);
    int counts[256] = { 0 };
    byte base = 0;
    for (int i = 0; i < detail_cells; i++) {
        const byte voxel = detail.grid[i];
        if (voxel && ++counts[voxel] > counts[base]) {
            base = voxel;
        }
    }
    byte* guide = malloc(cells);
    for (int i = 0; i < cells; i++) {
        guide[i] = shape.grid[i] ? base : 0;
    }
    for (int i = 0; i < cells; i++) {
        model_wfc_accent(shape, detail, model_wfc_sample_position(i, shape.size, detail.size),
            model_wfc_sample_position(i, shape.size, shape.size), guide, base, counts, 0);
    }
    // Also project tiny accents that fall between sample centres.
    for (int i = 0; i < detail_cells; i++) {
        model_wfc_accent(shape, detail, model_wfc_sample_position(i, detail.size, detail.size),
            model_wfc_sample_position(i, detail.size, shape.size), guide, base, counts, 0);
    }
    return guide;
}

static byte* model_wfc_resample(wfc_sample sample, int3 size) {
    const int cells = int3_array_size(size);
    byte* grid = malloc(cells);
    byte occupied = 0;
    for (int i = 0; i < cells; i++) {
        const int3 p = model_wfc_sample_position(i, size, sample.size);
        grid[i] = wfc_get(sample.grid, sample.size, p.x, p.y, p.z);
        occupied |= grid[i];
    }
    // A small, sparse exemplar may fall between every sample centre.
    if (!occupied) {
        for (int i = 0; i < int3_array_size(sample.size); i++) {
            if (sample.grid[i]) {
                const int3 p = model_wfc_sample_position(i, sample.size, size);
                grid[p.x + p.y * size.x + p.z * size.x * size.y] = sample.grid[i];
                break;
            }
        }
    }
    return grid;
}

static byte model_wfc_surface(wfc_sample sample, int3 p) {
    return !wfc_get(sample.grid, sample.size, p.x - 1, p.y, p.z) ||
        !wfc_get(sample.grid, sample.size, p.x + 1, p.y, p.z) ||
        !wfc_get(sample.grid, sample.size, p.x, p.y - 1, p.z) ||
        !wfc_get(sample.grid, sample.size, p.x, p.y + 1, p.z) ||
        !wfc_get(sample.grid, sample.size, p.x, p.y, p.z - 1) ||
        !wfc_get(sample.grid, sample.size, p.x, p.y, p.z + 1);
}

// Reapply small surface details after slicing the exemplars, so the split can change the material
// arrangement without dropping every landmark on the discarded side.
static void model_wfc_blend_details(wfc_sample shape, wfc_sample detail, byte* guide) {
    const int cells = int3_array_size(detail.size);
    int counts[256] = { 0 }, solid = 0;
    for (int i = 0; i < cells; i++) {
        if (detail.grid[i]) {
            counts[detail.grid[i]]++;
            solid++;
        }
    }
    for (int i = 0; i < cells; i++) {
        const byte v = detail.grid[i];
        if (!v || counts[v] * 10 >= solid) {
            continue;
        }
        const int3 p = model_wfc_sample_position(i, detail.size, detail.size);
        if (!model_wfc_surface(detail, p) || (shape.grid[i] == v && model_wfc_surface(shape, p))) {
            continue;
        }
        model_wfc_accent(shape, detail, p, p, guide, 0, counts, 1);
    }
}

// A seeded split supplies transition patches between the two palettes. Both exemplars are sampled on the same grid.
static byte* model_wfc_blend(const byte* first, const byte* second, int3 size, uint seed) {
    const int cells = int3_array_size(size);
    const int extent[] = { size.x, size.y, size.z };
    int axis = seed_rand(seed) % 3;
    for (int i = 0; i < 2 && extent[axis] == 1; i++) {
        axis = (axis + 1) % 3;
    }
    const byte reverse = seed_rand(seed + 1) & 1;
    byte* guide = malloc(cells);
    byte used[2] = { 0 };
    for (int i = 0; i < cells; i++) {
        const int3 p = model_wfc_sample_position(i, size, size);
        const int coord[] = { p.x, p.y, p.z };
        const int cross = (axis + 1) % 3;
        const int slope = (seed & 2) ? 1 : -1;
        const int tilt = slope * (2 * coord[cross] + 1 - extent[cross]) / 3;
        const byte half = 2 * coord[axis] + 1 + tilt >= extent[axis];
        const byte side = half != reverse;
        guide[i] = side ? second[i] : first[i];
        used[side] |= guide[i];
    }
    // If a half missed all of an exemplar, select its occupied cells in the gaps.
    for (int i = 0; (!used[0] || !used[1]) && i < cells; i++) {
        if (!guide[i]) {
            guide[i] = first[i] ? first[i] : second[i];
        }
    }
    byte* surface = malloc(cells);
    memcpy(surface, guide, cells);
    model_wfc_blend_details((wfc_sample) { surface, size }, (wfc_sample) { first, size }, guide);
    model_wfc_blend_details((wfc_sample) { surface, size }, (wfc_sample) { second, size }, guide);
    free(surface);
    return guide;
}
