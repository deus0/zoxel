// Opt-in pure grid benchmark for the source models in chicken_head_views (zox_tst_wfc2_metrics=1).
#define wfc2_benchmark_seeds 32

static const int3 wfc2_faces[] = {
    { -1, 0, 0 }, { 1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 1 },
};

static byte wfc2_measure_surface(wfc_sample s, int3 p) {
    byte faces = 0;
    for (int i = 0; i < 6; i++) {
        const int3 d = wfc2_faces[i];
        faces |= !wfc_get(s.grid, s.size, p.x + d.x, p.y + d.y, p.z + d.z) << i;
    }
    return faces;
}

static int wfc2_measure_popcount(byte faces) {
    int count = 0;
    for (; faces; faces &= faces - 1) {
        count++;
    }
    return count;
}

static byte wfc2_known_patch(const wfc_patches* patches, wfc_sample sample, int3 p) {
    byte patch[27];
    for (int i = 0; i < patches->volume; i++) {
        patch[i] = wfc_get(sample.grid, sample.size, p.x + wfc_axis(patches, i, 0) + patches->offset.x,
            p.y + wfc_axis(patches, i, 1) + patches->offset.y, p.z + wfc_axis(patches, i, 2) + patches->offset.z);
    }
    for (int i = 0; i < patches->count; i++) {
        if (!memcmp(patch, patches->voxels + i * patches->volume, patches->volume)) {
            return 1;
        }
    }
    return 0;
}

void zox_tst_measure_wfc2(ecs* world, entity shape, entity detail, entity node) {
    int3 shape_size, detail_size;
    byte* a = model_voxels_grid(world, shape, &shape_size);
    byte* b = model_voxels_region(world, detail, &detail_size, zox_getv(node, Shape3Position), zox_getv(node, Shape3Size));
    wfc_palette palette = { 0 };
    if (!model_wfc_remap(world, shape, shape_size, a, &palette) || !model_wfc_remap(world, detail, detail_size, b, &palette)) {
        zox_loge("Missing WFC2 benchmark input");
        free(a);
        free(b);
        return;
    }
    const wfc_sample samples[] = { { a, shape_size }, { b, detail_size } };
    const ushort rules = zox_getv(node, WfcRules);
    const wfc_sample library[] = { samples[0], samples[0], samples[1] };
    wfc_patches patterns = wfc_patches_learn(library, 3, wfc_patch_size, 0, 1);
    const int donor_cells = int3_array_size(detail_size);
    int materials[256] = { 0 }, donor_solid = 0;
    for (int i = 0; i < donor_cells; i++) {
        if (b[i]) {
            materials[b[i]]++;
            donor_solid++;
        }
    }
    for (byte mode = wfc2_blend; mode <= wfc2_shaped; mode++) {
        const int3 size = mode == wfc2_shaped ? shape_size : (int3) {
            (shape_size.x + detail_size.x + 1) / 2, (shape_size.y + detail_size.y + 1) / 2,
            (shape_size.z + detail_size.z + 1) / 2 };
        const int cells = int3_array_size(size);
        byte* grids = calloc(wfc2_benchmark_seeds, cells);
        byte* copy = malloc(cells);
        byte* reference = model_wfc_resample(samples[0], size);
        byte* other = model_wfc_resample(samples[1], size);
        const byte order = mode == wfc2_blend && shape > detail;
        int successes = 0, attempts = 0, collapses = 0, fallbacks = 0, unique = 0;
        size_t bytes = 0;
        double ms = 0, iou = 0, other_iou = 0, retained = 0, placement = 0, connected = 0, rough = 0, compatible = 0, diversity = 0, seams = 0;
        for (uint seed = 1; seed <= wfc2_benchmark_seeds; seed++) {
            byte* out = grids + (seed - 1) * cells;
            wfc_measurement metrics = { 0 };
            const double start = get_time_ms();
            const byte made = model_wfc_generate_pair(samples[order], samples[!order], out, size, seed, rules, mode, &metrics);
            ms += get_time_ms() - start;
            successes += made;
            attempts += metrics.attempts;
            collapses += metrics.collapses;
            fallbacks += metrics.fallbacks;
            bytes = metrics.wave_bytes > bytes ? metrics.wave_bytes : bytes;
            if (!made) {
                continue;
            }
            int solid = 0, intersect = 0, combined = 0, other_intersect = 0, other_combined = 0;
            int faces = 0, known = 0, boundaries = 0;
            byte seen[256] = { 0 };
            const wfc_sample result = { out, size };
            for (int i = 0; i < cells; i++) {
                intersect += out[i] && reference[i];
                combined += out[i] || reference[i];
                other_intersect += out[i] && other[i];
                other_combined += out[i] || other[i];
                if (!out[i]) {
                    continue;
                }
                const int3 p = model_wfc_sample_position(i, size, size);
                const byte side = wfc2_measure_surface(result, p);
                faces += wfc2_measure_popcount(side);
                seen[out[i]] |= side;
                solid++;
                known += wfc2_known_patch(&patterns, result, p);
                for (int k = 1; k < 6; k += 2) {
                    const int3 d = wfc2_faces[k];
                    const byte v = wfc_get(out, size, p.x + d.x, p.y + d.y, p.z + d.z);
                    boundaries += v && v != out[i];
                }
            }
            float distance = 0;
            int landmarks = 0, colors = 0, found = 0;
            for (int v = 1; v < 256; v++) {
                if (materials[v] && materials[v] * 10 < donor_solid) {
                    colors++;
                    found += seen[v] != 0;
                }
            }
            for (int i = 0; i < donor_cells; i++) {
                if (!b[i] || materials[b[i]] * 10 >= donor_solid) {
                    continue;
                }
                const byte side = wfc2_measure_surface(samples[1], model_wfc_sample_position(i, detail_size, detail_size));
                if (!side) {
                    continue;
                }
                const int3 target = model_wfc_sample_position(i, detail_size, size);
                float nearest = 1;
                for (int j = 0; j < cells; j++) {
                    if (out[j] == b[i]) {
                        const int3 p = model_wfc_sample_position(j, size, size);
                        if (side & wfc2_measure_surface(result, p)) {
                            const float d = (fabsf(p.x - target.x) / size.x + fabsf(p.y - target.y) / size.y +
                                fabsf(p.z - target.z) / size.z) / 3;
                            nearest = fminf(nearest, d);
                        }
                    }
                }
                distance += nearest;
                landmarks++;
            }
            memcpy(copy, out, cells);
            byte grounded;
            connected += (double) wfc_keep_one_piece(copy, size, &grounded) / int_max(solid, 1);
            iou += (double) intersect / int_max(combined, 1);
            other_iou += (double) other_intersect / int_max(other_combined, 1);
            retained += (double) found / int_max(colors, 1);
            placement += distance / int_max(landmarks, 1);
            rough += (double) faces / pow(int_max(solid, 1), 2.0 / 3.0);
            compatible += (double) known / int_max(solid, 1);
            seams += (double) boundaries / int_max(solid, 1);
            byte distinct = 1;
            for (uint k = 0; k + 1 < seed; k++) {
                const byte* previous = grids + k * cells;
                distinct &= memcmp(out, previous, cells) != 0;
                if (k + 2 == seed) {
                    int different = 0, union_solid = 0;
                    for (int j = 0; j < cells; j++) {
                        different += out[j] != previous[j];
                        union_solid += out[j] || previous[j];
                    }
                    diversity += (double) different / int_max(union_solid, 1);
                }
            }
            unique += distinct;
        }
        const int made = int_max(successes, 1);
        zox_log("[wfc2 metrics] %s success=%i attempts=%i collapses=%i fallbacks=%i ms=%.1f peak_wave=%zu "
            "shape=%.3f donor=%.3f retained=%.3f placement=%.3f connected=%.3f roughness=%.3f compatible=%.3f "
            "seams=%.3f unique=%i diversity=%.3f", mode == wfc2_shaped ? "Shaped" : "Blend", successes,
            attempts, collapses, fallbacks, ms, bytes, iou / made, other_iou / made, retained / made,
            placement / made, connected / made, rough / made, compatible / made, seams / made, unique,
            diversity / (wfc2_benchmark_seeds - 1));
        free(other);
        free(reference);
        free(copy);
        free(grids);
    }
    wfc_patches_dispose(&patterns);
    free(b);
    free(a);
}
