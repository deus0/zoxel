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

// Coarse collapse can lose a one-voxel marking or extremity when restoring the full lattice.
// Recover selected source sites that still have support on the projected result.
static void wfc_volume_restore_features(wfc_sample source, byte* grid, int3 size, const byte* mask,
    byte body, wfc_feature_settings settings, uint seed)
{
    if (!settings.strength) return;
    wfc_discovery found = wfc_discover(source, settings.scale, settings.sensitivity);
    if (!found.cells) return;
    const int length = int3_array_size(size);
    byte* projected = malloc(length);
    if (!projected) {
        free(found.cells);
        return;
    }
    memcpy(projected, grid, length);
    const wfc_volume_box bounds = wfc_volume_bounds(source);
    const int choice = settings.strength * settings.anchor / 100;
    for (int i = 0; i < int3_array_size(source.size); i++) {
        const wfc_feature_cell feature = found.cells[i];
        const byte accent = feature.flags & wfc_feature_material;
        if (!accent && !(feature.flags & (wfc_feature_protrusion | wfc_feature_bridge))) continue;
        const int3 p = model_wfc_sample_position(i, source.size, size);
        const int cell = int3_array_index2(p, size);
        if ((mask && mask[cell] & wfc_blocked) || (grid[cell] && (!accent || grid[cell] != body))) continue;
        int3 group = model_wfc_sample_position(i, source.size, source.size);
        for (int axis = 0; (feature.flags & wfc_feature_mirrored) && axis < 3; axis++) {
            if (found.symmetry[axis] < 80) continue;
            int* coord = int3_axis(&group, axis);
            const int reflected = 2 * wfc_cluster_axis(bounds.start, axis) + wfc_cluster_axis(bounds.size, axis) - 1 - *coord;
            *coord = int_min(*coord, reflected);
        }
        const uint key = int3_array_index2(group, source.size);
        const uint roll = seed_rand(seed ^ (key * 2654435761u)) % 100;
        const int keep = choice * (accent ? 100 : 100 - settings.variation / 2) / 100;
        if (roll >= (uint) keep) continue;
        byte attached = 0;
        for (int side = 0; side < 6 && !attached; side++) {
            const int3 q = int3_add(p, wfc_face_directions[side]);
            attached = wfc_get(projected, size, q.x, q.y, q.z) != 0;
        }
        if (attached) grid[cell] = accent ? source.grid[i] : body;
    }
    free(projected);
    free(found.cells);
}

// Refine the projected body. Keep donor markings and their projection frame.
static void wfc_volume_refine_surface(wfc_sample original, wfc_sample target, wfc_sample reference, wfc_sample solved,
    byte* output, const byte* mask, byte body, wfc_feature_settings settings, wfc_hierarchy_settings hierarchy, uint seed)
{
    const int length = int3_array_size(target.size);
    wfc_discovery features = { 0 };
    if (settings.strength) features = wfc_discover(original, settings.scale, settings.sensitivity);
    const int variation = hierarchy.variation * (100 - hierarchy.strength / 2) / 100;
    for (int i = 0; i < length; i++) {
        const int3 at = model_wfc_sample_position(i, target.size, target.size);
        const int3 cell = model_wfc_sample_position(i, target.size, solved.size);
        const int j = int3_array_index2(cell, solved.size);
        const byte wanted = solved.grid[j] ? body : 0;
        if ((reference.grid[j] != 0) == (wanted != 0) || (output[i] != 0) == (wanted != 0) ||
            (output[i] && output[i] != body) ||
            (mask && !wfc_mask_allows(mask[i], wanted)) ||
            (!wanted && !target.grid[i])) continue;
        if ((original.grid[i] != 0) != (wanted != 0) &&
            (int) (seed_rand(seed ^ (uint) j * 2654435761u) % 100) >= variation) continue;
        byte protected = features.cells && features.cells[i].score;
        int support = 0, neighbours = 0;
        for (int side = 0; side < 6; side++) {
            const int3 p = int3_add(at, wfc_face_directions[side]);
            if (wfc_get(original.grid, original.size, p.x, p.y, p.z) && features.cells) {
                protected |= features.cells[int3_array_index2(p, original.size)].score != 0;
            }
            support += wfc_get(target.grid, target.size, p.x, p.y, p.z) != 0;
            neighbours += wfc_get(output, target.size, p.x, p.y, p.z) != 0;
        }
        // Add only immediately supported cells and never cut joints or bridges.
        if (!protected && (wanted ? support >= 2 && neighbours : neighbours == 1)) output[i] = wanted;
    }
    free(features.cells);
}

static byte wfc_volume_generate(wfc_sample first, wfc_sample second, byte* out, int3 size, uint seed, ushort rules,
    byte body, byte mode, wfc_measurement* metrics, const byte* mask, wfc_feature_settings settings, wfc_hierarchy_settings hierarchy)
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
    byte multi_scale = wfc_hierarchy_active(coarse, hierarchy);
    byte* lattice_mask = multi_scale ? wfc_hierarchy_mask(mask, size, coarse, (wfc_sample) { 0 }) : NULL;
    byte made = wfc_generate_hierarchical(samples, 3, collapsed, coarse, seed, rules | wfc_rule_shaped,
        (int3) { 2, 2, 2 }, wfc_guide_accents | (multi_scale ? 0 : wfc_guide_volume), metrics, lattice_mask, settings, hierarchy);
    if (!made && multi_scale) {
        wfc_measurement pass = { 0 };
        made = wfc_generate_configured(samples, 3, collapsed, coarse, seed, rules | wfc_rule_shaped,
            (int3) { 2, 2, 2 }, wfc_guide_accents | wfc_guide_volume, metrics ? &pass : NULL, lattice_mask, settings);
        wfc_hierarchy_accumulate(metrics, &pass);
        if (metrics) metrics->fallbacks++;
        multi_scale = 0;
    }
    free(lattice_mask);
    if (made) {
        const wfc_sample solved = { collapsed, coarse };
        projection.target = target;
        projection.grid = out;
        projection.solved = &solved;
        projection.mask = mask;
        wfc_project_clusters(projection);
        wfc_reveal_clipped_feature(out, size, body, &clearance);
        if (multi_scale) {
            wfc_volume_refine_surface((wfc_sample) { full, size }, target, (wfc_sample) { guide, coarse }, solved, out,
                mask, body, settings, hierarchy, seed);
        }
        wfc_volume_restore_features(first, out, size, mask, body, settings, seed);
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
