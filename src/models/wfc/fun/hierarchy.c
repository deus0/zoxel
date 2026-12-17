#define wfc_hierarchy_max_levels 4

static int3 wfc_hierarchy_size(int3 size, int factor) {
    return (int3) { (size.x + factor - 1) / factor, (size.y + factor - 1) / factor, (size.z + factor - 1) / factor };
}

static byte wfc_hierarchy_active(int3 size, wfc_hierarchy_settings settings) {
    if (settings.levels < 2 || settings.scale < 2 || !settings.strength || settings.variation == 100 ||
        size.x <= 0 || size.y <= 0 || size.z <= 0) return 0;
    const int3 coarse = wfc_hierarchy_size(size, settings.scale);
    return int_max(coarse.x, int_max(coarse.y, coarse.z)) >= 4;
}

static int wfc_hierarchy_bound(int index, int from, int to) {
    return (2 * index * from + to - 1) / (2 * to);
}

// Each coarse cell represents a disjoint block of the source lattice.
static byte* wfc_hierarchy_pool(wfc_sample sample, int3 size) {
    byte* grid = malloc(int3_array_size(size));
    if (!grid) return NULL;
    for (int i = 0; i < int3_array_size(size); i++) {
        const int3 at = model_wfc_sample_position(i, size, size);
        const int3 a = { wfc_hierarchy_bound(at.x, sample.size.x, size.x), wfc_hierarchy_bound(at.y, sample.size.y, size.y),
            wfc_hierarchy_bound(at.z, sample.size.z, size.z) };
        const int3 b = { wfc_hierarchy_bound(at.x + 1, sample.size.x, size.x), wfc_hierarchy_bound(at.y + 1, sample.size.y, size.y),
            wfc_hierarchy_bound(at.z + 1, sample.size.z, size.z) };
        int counts[256] = { 0 };
        byte dominant = 0;
        for (int z = a.z; z < b.z; z++)
        for (int y = a.y; y < b.y; y++)
        for (int x = a.x; x < b.x; x++) {
            const byte voxel = sample.grid[int3_array_index2((int3) { x, y, z }, sample.size)];
            counts[voxel]++;
            if (voxel && (!dominant || counts[voxel] > counts[dominant])) dominant = voxel;
        }
        const int cells = (b.x - a.x) * (b.y - a.y) * (b.z - a.z);
        grid[i] = counts[0] * 3 <= cells * 2 ? dominant : 0;
    }
    return grid;
}

static void wfc_hierarchy_accumulate(wfc_measurement* total, const wfc_measurement* pass) {
    if (!total) return;
    total->attempts += pass->attempts;
    total->collapses += pass->collapses;
    total->fallbacks += pass->fallbacks;
    if (pass->wave_bytes > total->wave_bytes) total->wave_bytes = pass->wave_bytes;
}

static byte* wfc_hierarchy_mask(const byte* shape, int3 full, int3 size, wfc_sample parent) {
    if (!shape && !parent.grid) return NULL;
    const int length = int3_array_size(size);
    byte* mask = calloc(length, 1);
    if (!mask) return NULL;
    if (shape && int3_equals(full, size)) {
        memcpy(mask, shape, length);
    } else if (shape) {
        // Mixed fine cells can differ in occupancy. Only unanimous hard constraints transfer as hard constraints.
        byte* seen = calloc(length, 1);
        if (!seen) {
            free(mask);
            return NULL;
        }
        for (int i = 0; i < int3_array_size(full); i++) {
            const int j = int3_array_index2(model_wfc_sample_position(i, full, size), size);
            if (!seen[j]) {
                mask[j] = shape[i];
                seen[j] = 1;
            } else {
                mask[j] &= shape[i];
            }
        }
        free(seen);
    }
    for (int i = 0; parent.grid && i < length; i++) {
        const int3 at = model_wfc_sample_position(i, size, parent.size);
        mask[i] |= parent.grid[int3_array_index2(at, parent.size)] ? wfc_parent_solid : wfc_parent_air;
    }
    return mask;
}

// Both WFC nodes use at most two live coarse grids. A contradictory coarse solve can be skipped.
static byte wfc_generate_hierarchical(const wfc_sample* samples, int sample_count, byte* out, int3 size, uint seed,
    ushort rules, int3 patch, byte guide_rules, wfc_measurement* metrics, const byte* mask, wfc_feature_settings features,
    wfc_hierarchy_settings hierarchy)
{
    if (!wfc_hierarchy_active(size, hierarchy) || sample_count > 3 || wfc_mask_contradicts(mask, int3_array_size(size))) {
        return wfc_generate_configured(samples, sample_count, out, size, seed, rules, patch, guide_rules, metrics, mask, features);
    }
    int factors[wfc_hierarchy_max_levels] = { 1 };
    int levels = 1;
    for (; levels < int_min(hierarchy.levels, wfc_hierarchy_max_levels); levels++) {
        const int factor = factors[levels - 1] * hierarchy.scale;
        const int3 extent = wfc_hierarchy_size(size, factor);
        if (int_max(extent.x, int_max(extent.y, extent.z)) < 4) break;
        factors[levels] = factor;
    }

    wfc_sample parent = { 0 };
    byte* previous = NULL;
    features.structure_weight = hierarchy.strength * (100 - hierarchy.variation) / 100;
    for (int level = levels - 1; level > 0; level--) {
        wfc_sample coarse[3] = { 0 };
        const int3 extent = wfc_hierarchy_size(size, factors[level]);
        byte* generated = malloc(int3_array_size(extent));
        byte* inherited = wfc_hierarchy_mask(mask, size, extent, parent);
        byte ready = generated && (!(mask || parent.grid) || inherited);
        for (int i = 0; i < sample_count; i++) {
            coarse[i].size = wfc_hierarchy_size(samples[i].size, factors[level]);
            coarse[i].grid = wfc_hierarchy_pool(samples[i], coarse[i].size);
            ready &= coarse[i].grid != NULL;
        }
        wfc_measurement pass = { 0 };
        const byte made = ready && wfc_generate_configured(coarse, sample_count, generated, extent,
            seed_rand(seed ^ (uint) factors[level]), rules, patch, guide_rules, metrics ? &pass : NULL, inherited, features);
        wfc_hierarchy_accumulate(metrics, &pass);
        if (metrics) {
            metrics->hierarchy_solved += made;
            metrics->hierarchy_skipped += !made;
        }
        for (int i = 0; i < sample_count; i++) free((void*) coarse[i].grid);
        free(inherited);
        if (made) {
            free(previous);
            previous = generated;
            parent = (wfc_sample) { previous, extent };
            if (metrics && metrics->stage) metrics->stage(parent, factors[level], metrics->stage_context);
        } else {
            free(generated);
        }
    }
    byte* inherited = parent.grid ? wfc_hierarchy_mask(mask, size, size, parent) : NULL;
    free(previous);
    wfc_measurement pass = { 0 };
    byte made = wfc_generate_configured(samples, sample_count, out, size, seed,
        rules, patch, guide_rules, metrics ? &pass : NULL, inherited ? inherited : mask, features);
    wfc_hierarchy_accumulate(metrics, &pass);
    if (!made && inherited) {
        pass = (wfc_measurement) { 0 };
        made = wfc_generate_configured(samples, sample_count, out, size, seed,
            rules, patch, guide_rules, metrics ? &pass : NULL, mask, features);
        wfc_hierarchy_accumulate(metrics, &pass);
        if (metrics) metrics->fallbacks++;
    }
    if (made && metrics && metrics->stage) metrics->stage((wfc_sample) { out, size }, 1, metrics->stage_context);
    free(inherited);
    return made;
}
