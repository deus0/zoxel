enum {
    wfc_blocked = 1,
    wfc_required = 2,
    wfc_prefer_solid = 4,
    wfc_prefer_air = 8,
    wfc_parent_solid = 16,
    wfc_parent_air = 32,
};

static byte wfc_mask_allows(byte constraint, byte voxel) {
    return voxel ? !(constraint & wfc_blocked) : !(constraint & wfc_required);
}

static byte wfc_mask_contradicts(const byte* mask, int cells) {
    if (mask) {
        for (int i = 0; i < cells; i++) {
            if ((mask[i] & (wfc_blocked | wfc_required)) == (wfc_blocked | wfc_required)) {
                return 1;
            }
        }
    }
    return 0;
}

static byte wfc_mask_accepts(const byte* mask, const byte* grid, int cells) {
    if (mask) {
        for (int i = 0; i < cells; i++) {
            if (!wfc_mask_allows(mask[i], grid[i])) {
                return 0;
            }
        }
    }
    return 1;
}

static byte wfc_mask_cell(const byte* mask, int3 full, int3 cell, ushort rules) {
    if (!mask) {
        return 0;
    }
    const int row = (cell.z * full.y + cell.y) * full.x;
    const byte local = mask[row + cell.x];
    return rules & wfc_rule_mirror_x ? local | mask[row + full.x - 1 - cell.x] : local;
}

static float wfc_mask_bias(byte constraint, byte voxel, byte structure_weight) {
    const byte preference = constraint & (wfc_prefer_solid | wfc_prefer_air);
    const byte parent = constraint & (wfc_parent_solid | wfc_parent_air);
    const float shape = preference == (voxel ? wfc_prefer_solid : wfc_prefer_air) ? 4.0f : 1.0f;
    const float structure = parent == (voxel ? wfc_parent_solid : wfc_parent_air) ? 1 + structure_weight * 0.12f : 1;
    return shape * structure;
}
