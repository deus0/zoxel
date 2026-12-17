enum {
    wfc_feature_material = 1,
    wfc_feature_surface = 2,
    wfc_feature_protrusion = 4,
    wfc_feature_bridge = 8,
    wfc_feature_mirrored = 16,
};

static int wfc_feature_span(wfc_sample sample, int3 position, int axis, int radius) {
    int span = 1;
    for (int direction = -1; direction <= 1; direction += 2) {
        int3 at = position;
        for (int step = 0; step < radius; step++) {
            *int3_axis(&at, axis) += direction;
            if (!wfc_get(sample.grid, sample.size, at.x, at.y, at.z)) break;
            span++;
        }
    }
    return span;
}

static wfc_discovery wfc_discover(wfc_sample sample, byte scale, byte sensitivity) {
    wfc_discovery result = { 0 };
    const int length = int3_array_size(sample.size);
    if (!sample.grid || length <= 0) return result;
    wfc_clusters clusters = wfc_find_clusters(sample, 0);
    if (!clusters.ids) return result;
    result.cells = calloc(length, sizeof(*result.cells));
    if (!result.cells) {
        wfc_free_clusters(&clusters);
        return result;
    }

    int3 low = sample.size, high = int3_zero;
    int solid = 0;
    for (int i = 0; i < clusters.count; i++) {
        const wfc_cluster* region = &clusters.items[i];
        low = (int3) { int_min(low.x, region->low.x), int_min(low.y, region->low.y), int_min(low.z, region->low.z) };
        high = (int3) { int_max(high.x, region->high.x), int_max(high.y, region->high.y), int_max(high.z, region->high.z) };
        solid += region->volume;
    }
    int matches[3] = { 0 };
    for (int i = 0; i < length; i++) {
        if (!sample.grid[i]) continue;
        const int3 p = model_wfc_sample_position(i, sample.size, sample.size);
        for (int axis = 0; axis < 3; axis++) {
            int3 other = p;
            *int3_axis(&other, axis) = *int3_axis(&low, axis) + *int3_axis(&high, axis) - *int3_axis(&other, axis);
            matches[axis] += sample.grid[i] == sample.grid[int3_array_index2(other, sample.size)];
        }
    }
    for (int axis = 0; solid && axis < 3; axis++) {
        if (*int3_axis(&high, axis) > *int3_axis(&low, axis)) result.symmetry[axis] = 100 * matches[axis] / solid;
    }
    if (solid) {
        result.low = low;
        result.high = high;
    }

    const int radius = int_clamp(scale, 1, 8);
    const int threshold = 105 - int_clamp(sensitivity, 0, 100) * 3 / 4;
    for (int i = 0; i < length; i++) {
        if (!clusters.ids[i]) continue;
        const int3 p = model_wfc_sample_position(i, sample.size, sample.size);
        const wfc_cluster* region = &clusters.items[clusters.ids[i] - 1];
        int exposed = 0;
        byte support = 0;
        for (int side = 0; side < 6; side++) {
            const int3 at = int3_add(p, wfc_face_directions[side]);
            if (wfc_get(sample.grid, sample.size, at.x, at.y, at.z)) {
                support |= 1 << side;
            } else {
                exposed++;
            }
        }
        if (!exposed) continue;
        byte flags = wfc_feature_surface;
        int score = 10 * exposed;
        if (region->volume * 6 <= solid) {
            flags |= wfc_feature_material;
            score += 56;
        }
        int thin = 0;
        byte mirror_axes = 0;
        for (int axis = 0; axis < 3; axis++) {
            const int span = wfc_feature_span(sample, p, axis, radius);
            thin += span <= radius;
        }
        if (thin >= 2 && exposed >= 3) {
            flags |= exposed == 4 && thin == 2 ? wfc_feature_bridge : wfc_feature_protrusion;
            score += 35;
        }
        if (score < threshold) continue;
        for (int axis = 0; axis < 3; axis++) {
            if (result.symmetry[axis] < 80) continue;
            int3 other = p;
            *int3_axis(&other, axis) = *int3_axis(&low, axis) + *int3_axis(&high, axis) - *int3_axis(&other, axis);
            const int reflected = int3_array_index2(other, sample.size);
            if (reflected != i && sample.grid[i] == sample.grid[reflected]) mirror_axes |= 1 << axis;
        }
        if (mirror_axes) flags |= wfc_feature_mirrored;
        result.cells[i] = (wfc_feature_cell) { clusters.ids[i], score, flags, support, mirror_axes };
        result.count++;
    }
    wfc_free_clusters(&clusters);
    return result;
}
