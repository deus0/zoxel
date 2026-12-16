// the source's voxel at a cell's share of the box (its middle's, as anchored), at row y unless it's -1
static byte wfc_source_at(const wfc_patches* p, int3 cell, int3 full, int y) {
    const int3 ss = p->source_size;
    return wfc_get(p->source, ss,
        (int) ((cell.x + 0.5f) / full.x * ss.x),
        y >= 0 ? y : (int) ((cell.y + 0.5f) / full.y * ss.y),
        (int) ((cell.z + 0.5f) / full.z * ss.z));
}

// whether patch k may sit on a cell: near where it is in the source, a floor one on the floor, what of it lies
//  outside the box air, and what lies past the mirror's line the same as its mirror
//  - size: the cells made (the lower half of full, mirrored)
static byte wfc_patch_fits(const wfc_patches* p, int k, int3 cell, int3 size, int3 full, ushort rules) {
    const byte* v = p->voxels + k * p->volume;
    if (rules & wfc_rule_anchored) {
        const float share[3] = {
            (cell.x + 0.5f) / full.x,
            (cell.y + 0.5f) / full.y,
            (cell.z + 0.5f) / full.z };
        const float* place = p->place + k * 6;
        for (int axis = 0; axis < 3; axis++) {
            if (share[axis] < place[axis] - wfc_anchor_slack || share[axis] > place[axis + 3] + wfc_anchor_slack) {
                return 0;
            }
        }
    }
    if (rules & wfc_rule_floor && cell.y == 0 && !p->floor[k]) {
        return 0;
    }
    // feet: solid where the source's feet are on its floor row, or (feet middle) only their middles (solid there and
    //  at their 4 sides), the edges and toes left to the patches: a squashed or stretched foot may fit no patches
    if (rules & wfc_rule_feet && cell.y == 0 && !v[p->middle]) {
        byte middle = wfc_source_at(p, cell, full, p->floor_y) != 0;
        for (int side = 0; side < 4 && middle && rules & wfc_rule_feet_middle; side++) {
            const int3 beside = { cell.x + (side == 0) - (side == 1), 0, cell.z + (side == 2) - (side == 3) };
            middle = wfc_source_at(p, beside, full, p->floor_y) != 0;
        }
        if (middle) {
            return 0;
        }
    }
    const byte mirror = rules & wfc_rule_mirror_x;
    for (int i = 0; i < p->volume; i++) {
        const int3 local = { wfc_axis(p, i, 0), wfc_axis(p, i, 1), wfc_axis(p, i, 2) };
        const int3 at = { cell.x + local.x + p->offset.x, cell.y + local.y + p->offset.y, cell.z + local.z + p->offset.z };
        if (mirror && at.x >= size.x && at.x < full.x) {
            // the other half: the same as the voxel it mirrors, if this patch holds it
            const int mirrored = full.x - 1 - at.x - cell.x - p->offset.x;
            if (mirrored >= 0 && mirrored < p->n.x && v[i] != v[i - local.x + mirrored]) {
                return 0;
            }
            continue;
        }
        const byte outside = at.x < 0 || at.y < 0 || at.z < 0 || at.x >= full.x || at.y >= size.y || at.z >= size.z;
        if (rules & wfc_rule_air_border && outside && v[i]) {
            return 0;
        }
    }
    return 1;
}

// shaped: how much more a patch is picked for the source's voxel at the cell's share of the box (wanted)
//  - the same voxel most, then solid where it's solid (or air where air), then anything
static float wfc_shape_weight(const wfc_patches* p, int k, byte wanted, ushort rules) {
    const byte voxel = p->voxels[k * p->volume + p->middle];
    if (!(rules & wfc_rule_shaped)) {
        return 1;
    }
    return voxel == wanted ? wfc_shape_bias : (voxel != 0) == (wanted != 0) ? wfc_shape_bias / 30 : 1;
}

static byte wfc_sample_at(wfc_sample sample, int3 cell, int3 full) {
    if (cell.x < 0 || cell.y < 0 || cell.z < 0 || cell.x >= full.x || cell.y >= full.y || cell.z >= full.z) {
        return 0;
    }
    return wfc_get(sample.grid, sample.size,
        (2 * cell.x + 1) * sample.size.x / (2 * full.x),
        (2 * cell.y + 1) * sample.size.y / (2 * full.y),
        (2 * cell.z + 1) * sample.size.z / (2 * full.z));
}

static float wfc_patch_weight(const wfc_patches* p, int k, int3 cell, int3 full, byte wanted, ushort rules) {
    if (!p->geometry_count) {
        return wfc_shape_weight(p, k, wanted, rules);
    }
    int matching = 0;
    const byte* patch = p->voxels + k * p->volume;
    for (int i = 0; i < p->volume; i++) {
        const int3 at = {
            cell.x + wfc_axis(p, i, 0) + p->offset.x,
            cell.y + wfc_axis(p, i, 1) + p->offset.y,
            cell.z + wfc_axis(p, i, 2) + p->offset.z,
        };
        for (int j = 0; j < p->geometry_count; j++) {
            const byte voxel = wfc_sample_at(p->geometry[j], at, full);
            matching += (patch[i] != 0) == (voxel != 0);
        }
    }
    // Geometry votes only on occupancy. Material uses the colour guide, independently of those votes.
    const float geometry = (float) (1u << (matching / (2 * p->geometry_count)));
    const byte material = wfc_source_at(p, cell, full, -1);
    const float color_bias = material && patch[p->middle] == material ? 8 : 1;
    const float* place = p->place + k * 6;
    const float share[] = { (cell.x + 0.5f) / full.x, (cell.y + 0.5f) / full.y, (cell.z + 0.5f) / full.z };
    float position = 1;
    for (int axis = 0; axis < 3; axis++) {
        if (share[axis] < place[axis] - wfc_anchor_slack || share[axis] > place[axis + 3] + wfc_anchor_slack) {
            position *= 0.5f;
        }
    }
    return geometry * color_bias * position;
}
