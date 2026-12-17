static int3 wfc_volume_lattice(int3 size) {
    const int limit = int_max(size.x, int_max(size.y, size.z));
    const int resolution = int_min(18, limit);
    return (int3) { int_max(1, (size.x * resolution + limit - 1) / limit),
        int_max(1, (size.y * resolution + limit - 1) / limit), int_max(1, (size.z * resolution + limit - 1) / limit) };
}

// Use a single neighbouring layer to blend the donor's structural reference
// towards the guide. Work from the original body so edits cannot cascade.
static byte* wfc_shape_volume(wfc_sample original, const byte* mask, byte body) {
    if (!mask) {
        return NULL;
    }
    const int cells = int3_array_size(original.size);
    byte* out = malloc(cells);
    for (int i = 0; i < cells; i++) {
        const byte constraint = mask[i];
        out[i] = original.grid[i];
        if (constraint & (wfc_blocked | wfc_required)) {
            out[i] = constraint & wfc_blocked ? 0 : body;
            continue;
        }
        const byte preference = constraint & (wfc_prefer_air | wfc_prefer_solid);
        if (preference != (out[i] ? wfc_prefer_air : wfc_prefer_solid)) {
            continue;
        }
        const int3 p = model_wfc_sample_position(i, original.size, original.size);
        int solid = 0;
        for (int d = 0; d < 6; d++) {
            const int3 q = int3_add(p, wfc_face_directions[d]);
            solid += wfc_get(original.grid, original.size, q.x, q.y, q.z) != 0;
        }
        if (!out[i] && solid >= 3) {
            out[i] = body;
        } else if (out[i] && solid <= 2) {
            out[i] = 0;
        }
    }
    return out;
}

static byte wfc_volume_generate(wfc_sample first, wfc_sample second, byte* out, int3 size, uint seed, ushort rules,
    byte body, byte mode, wfc_measurement* metrics, const byte* mask)
{
    if (size.x <= 0 || size.y <= 0 || size.z <= 0) {
        return 0;
    }
    memset(out, 0, int3_array_size(size));
    if (!body || wfc_mask_contradicts(mask, int3_array_size(size))) {
        return 0;
    }
    // Collapse at feature scale, then project the chosen surface relief on the original-resolution shape.
    // This keeps the shape's steps and curves even when the two input grids have very different resolutions.
    const int3 coarse = wfc_volume_lattice(size);
    const int3 donor_size = wfc_volume_lattice(second.size);
    byte* donor_grid = int3_equals(donor_size, second.size) ? NULL : model_wfc_resample(second, donor_size);
    const wfc_sample donor = { donor_grid ? donor_grid : second.grid, donor_size };
    int counts[256] = { 0 };
    const byte donor_body = wfc_volume_material(second, counts);
    wfc_clusters features = wfc_find_clusters(second, donor_body);
    byte* full = model_wfc_resample(first, size);
    byte* guided = wfc_shape_volume((wfc_sample) { full, size }, mask, body);
    wfc_clearance clearance = { 0 };
    wfc_projection projection = { .target = { guided ? guided : full, size }, .donor = second, .clusters = &features,
        .clearance = &clearance, .body = body, .donor_body = donor_body, .mode = mode, .seed = seed };
    wfc_project_clusters(projection);
    byte* inset = wfc_make_clearance(projection.target, clearance, mode);
    byte* constrained = inset ? wfc_shape_volume((wfc_sample) { inset, size }, mask, body) : guided;
    const wfc_sample target = { constrained ? constrained : inset ? inset : full, size };

    byte* target_grid = model_wfc_resample(target, coarse);
    const wfc_sample shape = { target_grid, coarse };
    const int cells = int3_array_size(coarse);
    byte* guide = malloc(cells);
    byte* collapsed = malloc(cells);
    projection.target = shape;
    projection.grid = guide;
    projection.clearance = NULL;
    wfc_project_clusters(projection);
    const wfc_sample samples[] = { { guide, coarse }, shape, donor };
    byte made = wfc_generate_samples(samples, 3, collapsed, coarse, seed, rules | wfc_rule_shaped,
        (int3) { 2, 2, 2 }, wfc_guide_accents | wfc_guide_volume, metrics);
    if (made) {
        const wfc_sample solved = { collapsed, coarse };
        projection.target = target;
        projection.grid = out;
        projection.solved = &solved;
        projection.mask = mask;
        wfc_project_clusters(projection);
        wfc_reveal_clipped_feature(out, size, body, &clearance);
        if (mask) {
            for (int i = 0; i < int3_array_size(size); i++) {
                if (mask[i] & wfc_blocked) {
                    out[i] = 0;
                } else if (!out[i] && mask[i] & wfc_required) {
                    out[i] = body;
                }
            }
            made = wfc_mask_accepts(mask, out, int3_array_size(size));
            if (!made) {
                memset(out, 0, int3_array_size(size));
            }
        }
    }
    wfc_free_clusters(&features);
    if (constrained != guided) {
        free(constrained);
    }
    free(guided);
    free(inset);
    free(full);
    free(donor_grid);
    free(collapsed);
    free(guide);
    free(target_grid);
    return made;
}
