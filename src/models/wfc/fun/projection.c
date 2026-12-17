static byte wfc_volume_material(wfc_sample sample, int* counts) {
    byte dominant = 0;
    for (int i = 0; i < int3_array_size(sample.size); i++) {
        const byte voxel = sample.grid[i];
        if (voxel && ++counts[voxel] > counts[dominant]) {
            dominant = voxel;
        }
    }
    return dominant;
}

typedef struct {
    int3 start;
    int3 size;
} wfc_volume_box;

static wfc_volume_box wfc_volume_bounds(wfc_sample sample) {
    int3 lower = sample.size, upper = int3_zero;
    for (int i = 0; i < int3_array_size(sample.size); i++) {
        if (!sample.grid[i]) {
            continue;
        }
        const int3 p = model_wfc_sample_position(i, sample.size, sample.size);
        lower = (int3) { int_min(lower.x, p.x), int_min(lower.y, p.y), int_min(lower.z, p.z) };
        upper = (int3) { int_max(upper.x, p.x + 1), int_max(upper.y, p.y + 1), int_max(upper.z, p.z + 1) };
    }
    return (wfc_volume_box) { lower, int3_sub(upper, lower) };
}

static int wfc_cluster_axis(int3 p, int axis) {
    return *int3_axis(&p, axis);
}

static int wfc_cluster_side(const wfc_cluster* feature) {
    int best = -1, score = 0;
    for (int side = 0; side < 6; side++) {
        if (!feature->faces[side]) {
            continue;
        }
        const int weight = feature->contacts[side] * 4 + feature->faces[side];
        if (weight > score) {
            best = side;
            score = weight;
        }
    }
    return best;
}

static int wfc_cluster_face_depth(wfc_sample donor, const int* ids, int id, int3 p, int side, byte body) {
    const int axis = side / 2;
    const int direction = side & 1 ? 1 : -1;
    const int limit = wfc_cluster_axis(donor.size, axis);
    int* along = int3_axis(&p, axis);
    int front = -1;
    int length = 0;
    for (*along = direction > 0 ? limit - 1 : 0; *along >= 0 && *along < limit; *along -= direction) {
        const int index = int3_array_index2(p, donor.size);
        if (ids[index] == id) {
            if (front < 0) {
                front = *along;
            }
            length = abs(front - *along) + 1;
        } else if (donor.grid[index]) {
            if (front >= 0 && donor.grid[index] == body) {
                return abs(front - *along);
            }
            break;
        } else if (front >= 0) {
            break;
        }
    }
    return length;
}

typedef struct {
    int3 low, high;
    int face_weight[6];
    byte face_material[6];
} wfc_clearance;

typedef struct {
    wfc_sample target, donor;
    wfc_volume_box frame, detail;
    const wfc_clusters* clusters;
    const wfc_sample* solved;
    wfc_clearance* clearance;
    const byte* mask;
    byte* grid;
    byte body, donor_body, mode;
    uint seed;
} wfc_projection;

static void wfc_project_column(const wfc_projection* projection, int3 p, int side, const wfc_cluster* feature,
    int relief, int extra) {
    const wfc_sample target = projection->target;
    const byte paint = feature->material;
    const int axis = side / 2;
    const int direction = side & 1 ? 1 : -1;
    const int limit = wfc_cluster_axis(target.size, axis);
    int* coordinate = int3_axis(&p, axis);
    for (*coordinate = direction > 0 ? limit - 1 : 0; *coordinate >= 0 && *coordinate < limit; *coordinate -= direction) {
        const int i = int3_array_index2(p, target.size);
        if (!target.grid[i]) {
            continue;
        }
        if (projection->solved && extra > 1) {
            const wfc_sample solved = *projection->solved;
            const int3 at = model_wfc_sample_position(i, target.size, solved.size);
            if (wfc_get(solved.grid, solved.size, at.x, at.y, at.z) != paint) {
                extra = 1;
            }
        }
        if (projection->clearance) {
            const int margin = direction > 0 ? limit - 1 - *coordinate : *coordinate;
            int3* pad = direction > 0 ? &projection->clearance->high : &projection->clearance->low;
            int* request = int3_axis(pad, axis);
            const int missing = relief + extra - margin;
            if (missing > 0) {
                *request = int_max(*request, missing);
                int* weight = projection->clearance->face_weight + side;
                if (*weight < feature->volume) {
                    *weight = feature->volume;
                    projection->clearance->face_material[side] = paint;
                }
            }
            return;
        }
        if (projection->grid[i] != projection->body) {
            return;
        }
        for (int step = 0; step <= relief + extra && *coordinate >= 0 && *coordinate < limit; step++, *coordinate += direction) {
            const int index = int3_array_index2(p, target.size);
            if ((projection->mask && !wfc_mask_allows(projection->mask[index], paint)) ||
                (projection->grid[index] && projection->grid[index] != projection->body)) {
                break;
            }
            projection->grid[index] = paint;
        }
        return;
    }
}

static void wfc_project_cluster(const wfc_projection* projection, int id) {
    const wfc_volume_box frame = projection->frame, detail = projection->detail;
    const wfc_cluster* feature = projection->clusters->items + id - 1;
    const int side = wfc_cluster_side(feature);
    if (side < 0) {
        return;
    }
    const int axis = side / 2;
    const int u = (axis + 1) % 3, v = (axis + 2) % 3;
    const int source_length = wfc_cluster_axis(detail.size, axis);
    const int length = wfc_cluster_axis(frame.size, axis);
    const int limit = int_max(2, length / (projection->mode == wfc2_shaped ? 6 : 4));
    // Seed a whole region together. Features of the same material share the
    // relief profile, including paired markings on opposite faces.
    const uint variant = seed_rand(projection->seed ^ ((uint) feature->material * 2654435761u));
    const int rounding = projection->clearance ? source_length - 1 : (int) (variant % source_length);
    const int range = int_max(2, length / (projection->mode == wfc2_shaped ? 12 : 8));
    const int extra = projection->clearance ? range - 1 : (int) ((variant >> 16) % range);
    const int thickness = wfc_cluster_axis(feature->high, axis) - wfc_cluster_axis(feature->low, axis) + 1;
    const int axes[] = { u, v };
    int lower[2], upper[2], sizes[2], spans[2], feature_low[2], feature_high[2];
    for (int i = 0; i < 2; i++) {
        sizes[i] = wfc_cluster_axis(detail.size, axes[i]);
        const int to = wfc_cluster_axis(frame.size, axes[i]);
        const int origin = wfc_cluster_axis(detail.start, axes[i]);
        feature_low[i] = wfc_cluster_axis(feature->low, axes[i]) - origin;
        feature_high[i] = wfc_cluster_axis(feature->high, axes[i]) - origin;
        const int start = feature_low[i] * to;
        const int end = (feature_high[i] + 1) * to;
        lower[i] = start / sizes[i];
        upper[i] = (end + sizes[i] - 1) / sizes[i];
        // Round each thick feature's footprint at its edges. This varies the
        // footprint as a whole and leaves thin markings at their mapped sites.
        if (!projection->clearance && thickness > 1 && upper[i] - lower[i] > 1) {
            const uint edge = (variant >> (i * 8)) % 3;
            lower[i] += edge == 1 && start % sizes[i];
            upper[i] -= edge == 2 && end % sizes[i];
        }
        spans[i] = to;
    }
    for (int y = lower[1]; y < upper[1]; y++)
    for (int x = lower[0]; x < upper[0]; x++) {
        int3 source = detail.start, cell = frame.start;
        *int3_axis(&source, u) += int_clamp((2 * x + 1) * sizes[0] / (2 * spans[0]), feature_low[0], feature_high[0]);
        *int3_axis(&source, v) += int_clamp((2 * y + 1) * sizes[1] / (2 * spans[1]), feature_low[1], feature_high[1]);
        *int3_axis(&cell, u) += x;
        *int3_axis(&cell, v) += y;
        const int depth = wfc_cluster_face_depth(projection->donor, projection->clusters->ids, id, source, side,
            projection->donor_body);
        if (!depth) {
            continue;
        }
        const int relief = depth > 1 ? int_min(limit, int_max(1, ((depth - 1) * length + rounding) / source_length)) : 0;
        wfc_project_column(projection, cell, side, feature, relief, relief ? int_min(extra, limit - relief) : 0);
    }
}

static void wfc_project_clusters(wfc_projection projection) {
    projection.frame = wfc_volume_bounds(projection.target);
    projection.detail = wfc_volume_bounds(projection.donor);
    if (!projection.clearance) {
        for (int i = 0; i < int3_array_size(projection.target.size); i++) {
            projection.grid[i] = projection.target.grid[i] ? projection.body : 0;
        }
    }
    if (projection.frame.size.x <= 0 || projection.frame.size.y <= 0 || projection.frame.size.z <= 0) {
        return;
    }
    for (int i = 0; i < projection.clusters->count; i++) {
        const wfc_cluster* feature = projection.clusters->items + i;
        int supports = 0;
        for (int side = 0; side < 6; side++) {
            supports += feature->contacts[side];
        }
        if (supports && feature->visible) {
            wfc_project_cluster(&projection, i + 1);
        }
    }
}

// The output box is fixed by the target. Reserve room only on faces where
// supported donor relief would otherwise be clipped by that box.
static byte* wfc_make_clearance(wfc_sample shape, wfc_clearance clearance, byte mode) {
    const int3 size = shape.size;
    for (int axis = 0; axis < 3; axis++) {
        const int extent = wfc_cluster_axis(size, axis);
        const int limit = extent >= 16 ? int_max(1, extent / (mode == wfc2_shaped ? 18 : 15)) : 0;
        int* low = int3_axis(&clearance.low, axis), *high = int3_axis(&clearance.high, axis);
        *low = int_min(limit, *low);
        *high = int_min(limit, *high);
    }
    const int3 inset = int3_sub(int3_sub(size, clearance.low), clearance.high);
    if (int3_equals(size, inset)) {
        return NULL;
    }
    byte* rescaled = model_wfc_resample(shape, inset);
    byte* grid = calloc(int3_array_size(size), 1);
    for (int z = 0; z < inset.z; z++)
    for (int y = 0; y < inset.y; y++) {
        const int3 p = { clearance.low.x, clearance.low.y + y, clearance.low.z + z };
        memcpy(grid + int3_array_index2(p, size), rescaled + (y + z * inset.y) * inset.x, inset.x);
    }
    free(rescaled);
    return grid;
}

// On compact grids, warping the entire body by one voxel changes too
// much of its silhouette. Expose clipped relief at the boundary instead.
static void wfc_reveal_clipped_feature(byte* grid, int3 size, byte body, const wfc_clearance* clearance) {
    int primary = 0;
    for (int side = 1; side < 6; side++) {
        if (clearance->face_weight[side] > clearance->face_weight[primary]) {
            primary = side;
        }
    }
    const int axis = primary / 2;
    const int extent = wfc_cluster_axis(size, axis);
    if (extent < 6 || extent >= 16 || clearance->face_weight[primary] <= 1) {
        return;
    }
    const byte paint = clearance->face_material[primary];
    const int u = (axis + 1) % 3, v = (axis + 2) % 3;
    int3 p = int3_zero;
    *int3_axis(&p, axis) = primary & 1 ? extent - 1 : 0;
    const int inward = (primary & 1 ? -1 : 1) * (axis == 0 ? 1 : axis == 1 ? size.x : size.x * size.y);
    const int width = wfc_cluster_axis(size, u), height = wfc_cluster_axis(size, v);
    byte clipped = 0;
    for (int y = 0; y < height && !clipped; y++)
    for (int x = 0; x < width && !clipped; x++) {
        *int3_axis(&p, u) = x;
        *int3_axis(&p, v) = y;
        const int i = int3_array_index2(p, size);
        clipped = grid[i] == paint && grid[i + inward] == paint;
    }
    if (!clipped) {
        return;
    }
    for (int y = 0; y < height; y++)
    for (int x = 0; x < width; x++) {
        *int3_axis(&p, u) = x;
        *int3_axis(&p, v) = y;
        const int i = int3_array_index2(p, size);
        if (grid[i] == body && grid[i + inward] == body) {
            grid[i] = 0;
        }
    }
}
