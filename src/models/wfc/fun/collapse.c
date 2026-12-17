// one try at filling cells (size) with patches, 0 on a contradiction
//  - possible (if given): the voxels some cell can still take once the box's rules have spread, before any pick: the
//    same for every seed, so a feature missing from it is lost by every try
static byte wfc_collapse(const wfc_patches* p, int3 size, int3 full, uint seed, ushort rules, int* chosen, byte* possible, const byte* mask) {
    const int words = p->words;
    const int cells = size.x * size.y * size.z;
    wfc_state s = { .p = p, .size = size };
    s.slabs = int_max(p->slabs[0], int_max(p->slabs[1], p->slabs[2]));
    s.wave = calloc((size_t) words * cells, sizeof(uint64_t));
    s.remaining = calloc(cells, sizeof(int));
    s.sum = calloc(cells, sizeof(float));
    s.sum_log = calloc(cells, sizeof(float));
    s.support = calloc((size_t) cells * 6 * s.slabs, sizeof(ushort));
    s.queue = malloc(sizeof(int) * ((size_t) cells * p->count + 1));
    // A native-size guide has matching learned patches. Hold its occupied cells, accent colours and exposed faces.
    const byte native = int3_equals(full, p->source_size) && !(rules & wfc_rule_mirror_x);
    const byte guided = native && p->preserve_accents;
    const byte blended = native && p->geometry_count == 2;
    // what fits each cell: inside, all of them; on the box's sides, floor and mirror only some
    for (int c = 0; c < cells; c++) {
        const int3 cell = { c % size.x, (c / size.x) % size.y, c / (size.x * size.y) };
        const byte constraint = wfc_mask_cell(mask, full, cell, rules);
        const byte hard = constraint & (wfc_blocked | wfc_required);
        const byte inside = !(rules & wfc_rule_anchored) && cell.x > 0 && cell.y > 0 && cell.z > 0 && cell.x < size.x - 1 && cell.y < size.y - 1 &&
            cell.z < size.z - 1;
        const byte wanted = guided ? p->source[c] : 0;
        byte accent_air = 0;
        byte neighbours = 0;
        if (guided) {
            for (int axis = 0; axis < 3; axis++) {
                for (byte upper = 0; upper < 2; upper++) {
                    const int beside = wfc_neighbour(&s, c, axis, upper);
                    if (beside >= 0) {
                        const byte near_voxel = p->source[beside];
                        neighbours += near_voxel != 0;
                        accent_air |= near_voxel && near_voxel != p->base;
                    }
                }
            }
        }
        const byte blend_material = c == p->blend_pin[0] || c == p->blend_pin[1] ? p->source[c] : 0;
        const byte occupied = blended && p->geometry[0].grid[c] != 0;
        const byte agree = blended && occupied == (p->geometry[1].grid[c] != 0);
        uint64_t* bits = s.wave + (size_t) c * words;
        for (int k = 0; k < p->count; k++) {
            const byte voxel = p->voxels[k * p->volume + p->middle];
            if (!wfc_mask_allows(constraint, voxel)) {
                continue;
            }
            if (!hard && ((p->constrain_volume && guided && (wanted != 0) != (voxel != 0)) ||
                (agree && occupied != (voxel != 0)) || (blend_material && voxel != blend_material) ||
                (voxel && guided && !wanted && (!neighbours || accent_air)) ||
                (guided && wanted && (wanted != p->base ? voxel != wanted :
                    !voxel && (neighbours >= 4 || accent_air))))) {
                continue;
            }
            if (inside || wfc_patch_fits(p, k, cell, size, full, rules)) {
                bits[k / 64] |= 1ull << (k % 64);
                s.remaining[c]++;
                s.sum[c] += p->weights[k];
                s.sum_log[c] += wfc_weight_log(p->weights[k]);
                for (int axis = 0; axis < 3; axis++) {
                    wfc_support(&s, c, axis, 0)[p->slab_lo[axis][k]]++;
                    wfc_support(&s, c, axis, 1)[p->slab_hi[axis][k]]++;
                }
            }
        }
        s.failed |= !s.remaining[c];
    }
    byte* feature = wfc_map_features(p, size, full, rules);
    int* prototypes = wfc_feature_prototypes(p, size, full);
    // patches with no support from a neighbour go
    for (int c = 0; c < cells && !s.failed; c++) {
        for (int axis = 0; axis < 3; axis++) {
            for (byte upper = 0; upper < 2; upper++) {
                const int n = wfc_neighbour(&s, c, axis, upper);
                if (n < 0) {
                    continue;
                }
                const ushort* support = wfc_support(&s, c, axis, upper);
                const int* theirs = (upper ? p->slab_lo : p->slab_hi)[axis];
                uint64_t* bits = s.wave + (size_t) n * words;
                for (int k = 0; k < p->count; k++) {
                    if ((bits[k / 64] >> (k % 64)) & 1 && !support[theirs[k]]) {
                        wfc_remove(&s, n, k);
                    }
                }
            }
        }
    }
    wfc_propagate(&s);
    for (int c = 0; c < cells && possible && !s.failed; c++) {
        const uint64_t* bits = s.wave + (size_t) c * words;
        for (int k = 0; k < p->count; k++) {
            if ((bits[k / 64] >> (k % 64)) & 1) {
                possible[p->voxels[k * p->volume + p->middle]] = 1;
            }
        }
    }
    while (!s.failed) {
        // the least sure cell left (a seeded nudge breaks ties), shaped: where the source has a feature first, the one
        //  with the fewest patches of its feature left first (by entropy, common features placed first narrowed a rare
        //  crest's cells to none of it: a pengu lost its crest every try); one with none left waits as any cell
        int best = -1;
        float lowest = 0;
        for (int c = 0; c < cells; c++) {
            if (s.remaining[c] <= 1) {
                continue;
            }
            int feature_left = 0;
            const uint64_t* cell_bits = s.wave + (size_t) c * words;
            for (int k = 0; k < p->count && feature[c]; k++) {
                feature_left += (cell_bits[k / 64] >> (k % 64)) & 1 && p->voxels[k * p->volume + p->middle] == feature[c];
            }
            const float priority = prototypes && prototypes[c] ?
                p->discovery.cells[prototypes[c] - 1].score * p->feature_settings.anchor * p->feature_settings.strength * 0.000004f : 0;
            const float entropy = (feature_left ? feature_left - 100000.0f : logf(s.sum[c]) - s.sum_log[c] / s.sum[c]) - priority +
                (seed_rand(seed ^ (uint) c * 2654435761u) & 1023) * 0.000001f;
            if (best < 0 || entropy < lowest) {
                best = c;
                lowest = entropy;
            }
        }
        if (best < 0) {
            break;
        }
        // it takes one of its patches, by their weights (shaped: the source's voxel at its share of the box favoured)
        uint64_t* bits = s.wave + (size_t) best * words;
        const int3 cell = { best % size.x, (best / size.x) % size.y, best / (size.x * size.y) };
        const byte constraint = wfc_mask_cell(mask, full, cell, rules);
        const int prototype = prototypes ? prototypes[best] : 0;
        const byte wanted = feature[best] ? feature[best] : wfc_source_at(p, cell, full, -1);
        // a feature's cell takes a patch of its feature while one's left: weighted, a crest's few patches (each once
        //  in the source) lost to the common ones on all its cells, every try, and the model was lost
        byte only = 0;
        for (int k = 0; k < p->count && feature[best] && !only; k++) {
            only = (bits[k / 64] >> (k % 64)) & 1 && p->voxels[k * p->volume + p->middle] == wanted;
        }
        float total = 0;
        for (int k = 0; k < p->count; k++) {
            if ((bits[k / 64] >> (k % 64)) & 1 && (!only || p->voxels[k * p->volume + p->middle] == wanted)) {
                const float bias = wfc_patch_weight(p, k, cell, full, wanted, rules) *
                    wfc_mask_bias(constraint, p->voxels[k * p->volume + p->middle], p->feature_settings.structure_weight) *
                    wfc_feature_bias(p, k, prototype);
                total += p->weights[k] * bias;
            }
        }
        seed = seed_rand(seed + 0x9E3779B9u);
        float roll = (float) seed / (float) UINT_MAX * total;
        int pick = -1;
        for (int k = 0; k < p->count; k++) {
            if ((bits[k / 64] >> (k % 64)) & 1 && (!only || p->voxels[k * p->volume + p->middle] == wanted)) {
                const float bias = wfc_patch_weight(p, k, cell, full, wanted, rules) *
                    wfc_mask_bias(constraint, p->voxels[k * p->volume + p->middle], p->feature_settings.structure_weight) *
                    wfc_feature_bias(p, k, prototype);
                pick = k;
                roll -= p->weights[k] * bias;
                if (roll <= 0) {
                    break;
                }
            }
        }
        for (int k = 0; k < p->count; k++) {
            if (k != pick && (bits[k / 64] >> (k % 64)) & 1) {
                wfc_remove(&s, best, k);
            }
        }
        wfc_propagate(&s);
    }
    for (int c = 0; c < cells && !s.failed; c++) {
        const uint64_t* bits = s.wave + (size_t) c * words;
        chosen[c] = -1;
        for (int w = 0; w < words && chosen[c] < 0; w++) {
            if (bits[w]) {
                chosen[c] = w * 64 + __builtin_ctzll(bits[w]);
            }
        }
    }
    const byte made = !s.failed;
    free(s.wave);
    free(s.remaining);
    free(s.sum);
    free(s.sum_log);
    free(s.support);
    free(s.queue);
    free(feature);
    free(prototypes);
    return made;
}
