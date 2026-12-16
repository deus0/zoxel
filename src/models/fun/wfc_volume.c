// Transfer exposed donor details onto the target's surface. Relief starts at a target voxel and
// grows only along an outward ray, with a limit proportional to the target's size.
static void wfc_volume_feature(wfc_sample target, wfc_sample donor, int3 at, int3 cell, byte* guide, byte body,
    byte donor_body, const int* counts, uint seed, const wfc_sample* solved)
{
    const byte voxel = wfc_get(donor.grid, donor.size, at.x, at.y, at.z);
    if (!voxel || voxel == donor_body) {
        return;
    }
    const int local[] = { cell.x, cell.y, cell.z };
    const int from[] = { at.x, at.y, at.z };
    const int extent[] = { target.size.x, target.size.y, target.size.z };
    const int donor_extent[] = { donor.size.x, donor.size.y, donor.size.z };
    const int stride[] = { 1, target.size.x, target.size.x * target.size.y };
    int axis = -1, direction = 0;
    float closest = 1;
    for (int a = 0; a < 3; a++) {
        for (int side = -1; side <= 1; side += 2) {
            const int3 next = { at.x + (a == 0) * side, at.y + (a == 1) * side, at.z + (a == 2) * side };
            if (wfc_get(donor.grid, donor.size, next.x, next.y, next.z)) {
                continue;
            }
            const int edge = side < 0 ? from[a] : donor_extent[a] - 1 - from[a];
            const float distance = (edge + 0.5f) / donor_extent[a];
            if (distance < closest) {
                closest = distance;
                axis = a;
                direction = side;
            }
        }
    }
    if (axis < 0) {
        return;
    }
    const int step = stride[axis] * direction;
    const int edge = direction < 0 ? 0 : extent[axis] - 1;
    int index = cell.x + cell.y * stride[1] + cell.z * stride[2] + (edge - local[axis]) * stride[axis];
    int surface = edge;
    while (surface >= 0 && surface < extent[axis] && !target.grid[index]) {
        surface -= direction;
        index -= step;
    }
    if (surface < 0 || surface >= extent[axis]) {
        return;
    }

    int relief = 0;
    const int core_edge = direction < 0 ? donor_extent[axis] - 1 : 0;
    for (int distance = 1; (from[axis] - direction * distance - core_edge) * direction >= 0; distance++) {
        const int3 inside = { at.x - (axis == 0) * direction * distance,
            at.y - (axis == 1) * direction * distance, at.z - (axis == 2) * direction * distance };
        const byte under = wfc_get(donor.grid, donor.size, inside.x, inside.y, inside.z);
        if (!under) {
            break;
        }
        if (under == donor_body) {
            const int limit = int_max(1, extent[axis] / 10);
            const int rounding = seed_rand(seed ^ ((uint) voxel * 2654435761u)) % donor_extent[axis];
            relief = int_min(limit, ((distance - 1) * extent[axis] + rounding) / donor_extent[axis]);
            break;
        }
    }
    for (int i = 0; i <= relief && surface >= 0 && surface < extent[axis]; i++, surface += direction, index += step) {
        if (guide[index] && guide[index] != body && counts[guide[index]] < counts[voxel]) {
            break;
        }
        if (solved && i > 1) {
            const int3 coarse = model_wfc_sample_position(index, target.size, solved->size);
            const byte chosen = wfc_get(solved->grid, solved->size, coarse.x, coarse.y, coarse.z);
            if (chosen != voxel) {
                break;
            }
        }
        guide[index] = voxel;
    }
}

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

static int3 wfc_volume_map(int3 p, wfc_volume_box from, wfc_volume_box to) {
    const int3 local = int3_sub(p, from.start);
    const int index = local.x + (local.y + local.z * from.size.y) * from.size.x;
    return int3_add(to.start, model_wfc_sample_position(index, from.size, to.size));
}

static void wfc_volume_guide(wfc_sample target, wfc_sample donor, byte* guide, byte body, uint seed,
    const wfc_sample* solved)
{
    int counts[256] = { 0 };
    const byte donor_body = wfc_volume_material(donor, counts);
    const wfc_volume_box frame = wfc_volume_bounds(target);
    const wfc_volume_box detail = wfc_volume_bounds(donor);
    const int cells = int3_array_size(target.size);
    for (int i = 0; i < cells; i++) {
        guide[i] = target.grid[i] ? body : 0;
    }
    // Match the occupied bounds. Empty padding in either model is outside the feature coordinate system.
    for (int i = 0; i < int3_array_size(frame.size); i++) {
        const int3 p = int3_add(frame.start, model_wfc_sample_position(i, frame.size, frame.size));
        wfc_volume_feature(target, donor, wfc_volume_map(p, frame, detail), p, guide, body, donor_body,
            counts, seed, solved);
    }
    // Keep small landmarks that fell between sample centres.
    for (int i = 0; i < int3_array_size(detail.size); i++) {
        const int3 p = int3_add(detail.start, model_wfc_sample_position(i, detail.size, detail.size));
        wfc_volume_feature(target, donor, p, wfc_volume_map(p, detail, frame), guide, body, donor_body,
            counts, seed, solved);
    }
}

static int3 wfc_volume_lattice(int3 size) {
    const int limit = int_max(size.x, int_max(size.y, size.z));
    const int resolution = int_min(18, limit);
    return (int3) { int_max(1, (size.x * resolution + limit - 1) / limit),
        int_max(1, (size.y * resolution + limit - 1) / limit), int_max(1, (size.z * resolution + limit - 1) / limit) };
}

static byte wfc_volume_generate(wfc_sample first, wfc_sample second, byte* out, int3 size, uint seed, ushort rules,
    byte body, wfc_measurement* metrics)
{
    if (size.x <= 0 || size.y <= 0 || size.z <= 0) {
        return 0;
    }
    memset(out, 0, int3_array_size(size));
    if (!body) {
        return 0;
    }
    // Collapse at feature scale, then project the chosen surface relief on the original-resolution shape.
    // This keeps the shape's steps and curves even when the two input grids have very different resolutions.
    const int3 coarse = wfc_volume_lattice(size);
    const int3 donor_size = wfc_volume_lattice(second.size);
    byte* donor_grid = int3_equals(donor_size, second.size) ? NULL : model_wfc_resample(second, donor_size);
    const wfc_sample donor = { donor_grid ? donor_grid : second.grid, donor_size };
    byte* target = model_wfc_resample(first, coarse);
    const wfc_sample shape = { target, coarse };
    const int cells = int3_array_size(coarse);
    byte* guide = malloc(cells);
    byte* collapsed = malloc(cells);
    wfc_volume_guide(shape, second, guide, body, seed, NULL);
    const wfc_sample samples[] = { { guide, coarse }, shape, donor };
    const byte made = wfc_generate_samples(samples, 3, collapsed, coarse, seed, rules | wfc_rule_shaped,
        (int3) { 2, 2, 2 }, wfc_guide_accents | wfc_guide_volume, metrics);
    if (made) {
        byte* full = model_wfc_resample(first, size);
        const wfc_sample solved = { collapsed, coarse };
        wfc_volume_guide((wfc_sample) { full, size }, second, out, body, seed, &solved);
        free(full);
    }
    free(donor_grid);
    free(collapsed);
    free(guide);
    free(target);
    return made;
}
