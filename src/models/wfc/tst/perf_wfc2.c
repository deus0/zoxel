// Opt-in pure grid benchmark for the source models in chicken_head_views (zox_tst_wfc2_metrics=1).
#define wfc2_benchmark_seeds 32

static byte wfc2_measure_surface(wfc_sample s, int3 p) {
    byte faces = 0;
    for (int i = 0; i < 6; i++) {
        const int3 d = wfc_face_directions[i];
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

// Count face-connected masses and the largest donor-only region. A joined seam can still leave
// a large contiguous region outside the target that is directly attributable to the donor.
static int wfc2_measure_components(byte* mask, int3 size, int* queue, int* largest) {
    int count = 0;
    *largest = 0;
    for (int i = 0; i < int3_array_size(size); i++) {
        if (!mask[i]) {
            continue;
        }
        int tail = 1;
        queue[0] = i;
        mask[i] = 0;
        for (int head = 0; head < tail; head++) {
            const int3 p = model_wfc_sample_position(queue[head], size, size);
            for (int side = 0; side < 6; side++) {
                const int3 d = wfc_face_directions[side];
                const int3 n = { p.x + d.x, p.y + d.y, p.z + d.z };
                if (wfc_get(mask, size, n.x, n.y, n.z)) {
                    const int j = n.x + n.y * size.x + n.z * size.x * size.y;
                    queue[tail++] = j;
                    mask[j] = 0;
                }
            }
        }
        *largest = int_max(*largest, tail);
        count++;
    }
    return count;
}

typedef struct {
    double retained, volume, proportions, visibility, placement;
} wfc2_cluster_scores;

static double wfc2_ratio_similarity(double a, double b) {
    return fmin(a, b) / fmax(a, b);
}

static float3 wfc2_cluster_position(const wfc_cluster* cluster, wfc_volume_box box) {
    return (float3) {
        ((double) cluster->sum[0] / cluster->volume + 0.5 - box.start.x) / box.size.x,
        ((double) cluster->sum[1] / cluster->volume + 0.5 - box.start.y) / box.size.y,
        ((double) cluster->sum[2] / cluster->volume + 0.5 - box.start.z) / box.size.z,
    };
}

// Match exposed components one-to-one by material and normalized centroid.
static void wfc2_score_clusters(const wfc_clusters* donor, wfc_volume_box donor_box,
    const wfc_clusters* output, wfc_volume_box target_box, wfc2_cluster_scores* totals)
{
    wfc2_cluster_scores scores = { 0 };
    const double magnification = (double) int3_array_size(target_box.size) / int3_array_size(donor_box.size);
    byte* used = calloc(output->count, 1);
    int landmarks = 0;
    for (int i = 0; i < donor->count; i++) {
        const wfc_cluster* source = donor->items + i;
        if (!source->visible) {
            continue;
        }
        landmarks++;
        const float3 loc = wfc2_cluster_position(source, donor_box);
        double distance = 1;
        int chosen = -1;
        for (int j = 0; j < output->count; j++) {
            const wfc_cluster* candidate = output->items + j;
            if (used[j] || !candidate->visible || candidate->material != source->material) {
                continue;
            }
            const float3 p = wfc2_cluster_position(candidate, target_box);
            const double d = (fabs(loc.x - p.x) + fabs(loc.y - p.y) + fabs(loc.z - p.z)) / 3;
            if (d < distance) {
                chosen = j;
                distance = d;
            }
        }
        scores.placement += distance;
        if (chosen < 0) {
            continue;
        }
        used[chosen] = 1;
        const wfc_cluster* result = output->items + chosen;
        const int3 a = int3_sub(source->high, source->low), b = int3_sub(result->high, result->low);
        scores.retained++;
        scores.volume += wfc2_ratio_similarity(source->volume * magnification, result->volume);
        scores.proportions += (
            wfc2_ratio_similarity((double) (a.x + 1) / donor_box.size.x, (double) (b.x + 1) / target_box.size.x) +
            wfc2_ratio_similarity((double) (a.y + 1) / donor_box.size.y, (double) (b.y + 1) / target_box.size.y) +
            wfc2_ratio_similarity((double) (a.z + 1) / donor_box.size.z, (double) (b.z + 1) / target_box.size.z)) / 3;
        scores.visibility += (double) result->visible / result->volume;
    }
    free(used);
    const int n = int_max(1, landmarks);
    totals->retained += scores.retained / n;
    totals->volume += scores.volume / n;
    totals->proportions += scores.proportions / n;
    totals->visibility += scores.visibility / n;
    totals->placement += scores.placement / n;
}

void zox_tst_measure_wfc2(ecs* world, entity shape, entity detail, entity node, entity comparison_shape) {
    const byte depth = zox_getv(shape, NodeDepth);
    const byte log_seeds = getenv("zox_tst_wfc2_depth_compare") != NULL;
    const int runs = wfc2_benchmark_seeds;
    const uint first_seed = 23;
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
    const entity pin = find_node_pin(world, node, zox_id(NodeInput), zox_id(PinShape));
    const entity guide_variable = pin ? zox_get_link(world, pin, VariableLink) : 0;
    const entity guide = guide_variable ? zox_get_link(world, guide_variable, ValueLink) : 0;
    const entity reference_shapes[] = { comparison_shape, 0, 0, 0 };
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
    int donor_counts[256] = { 0 };
    const byte donor_body = wfc_volume_material(samples[1], donor_counts);
    wfc_clusters donor_clusters = wfc_find_clusters(samples[1], donor_body);
    const wfc_volume_box donor_box = wfc_volume_bounds(samples[1]);
    for (byte mode = wfc2_blend; mode <= wfc2_shaped; mode++) {
        const byte volume = (rules & wfc_rule_target_volume) != 0;
        const int3 size = mode == wfc2_shaped || volume ? shape_size : (int3) {
            (shape_size.x + detail_size.x + 1) / 2, (shape_size.y + detail_size.y + 1) / 2,
            (shape_size.z + detail_size.z + 1) / 2 };
        const int cells = int3_array_size(size);
        byte* guide_mask = model_wfc_raster_mask(world, reference_shapes, size);
        const byte* applied = guide ? guide_mask : NULL;
        int violations = 0;
        double guide_overlap = 0;
        byte* grids = calloc(runs, cells);
        byte* copy = malloc(cells);
        int* queue = malloc(cells * sizeof(int));
        byte* reference = model_wfc_resample(samples[0], size);
        byte* other = model_wfc_resample(samples[1], size);
        const wfc_volume_box target_box = wfc_volume_bounds((wfc_sample) { reference, size });
        const byte volume_body = volume ? model_wfc_volume_material(samples[0], samples[1], mode, &palette) : 0;
        wfc2_cluster_scores cluster_scores = { 0 };
        const byte order = mode == wfc2_blend && !volume && shape > detail;
        int successes = 0, attempts = 0, collapses = 0, fallbacks = 0, unique = 0, unique_geometry = 0, pairs = 0;
        size_t bytes = 0;
        double ms = 0, iou = 0, other_iou = 0, retained = 0, placement = 0, connected = 0, rough = 0, compatible = 0, geometry_diversity = 0, color_diversity = 0, seams = 0;
        double components = 0, donor_chunk = 0, outside = 0;
        uint occupied = 0, invalid = 0;
        float3 normal_bounds = float3_zero;
        byte generated[wfc2_benchmark_seeds] = { 0 };
        for (int run = 0; run < runs; run++) {
            const uint seed = first_seed + run;
            byte* out = grids + run * cells;
            wfc_measurement metrics = { 0 };
            const double start = get_time_ms();
            const byte made = model_wfc_generate_pair_masked(samples[order], samples[!order], out, size, seed, rules, mode, &palette, &metrics, applied);
            const double elapsed = get_time_ms() - start;
            ms += elapsed;
            if (log_seeds) {
                zox_log("[wfc2 depth] mode=%i seed=%u success=%i attempts=%u fallbacks=%u ms=%.1f",
                    mode, seed, made, metrics.attempts, metrics.fallbacks, elapsed);
            }
            generated[run] = made;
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
            int guide_intersection = 0, guide_union = 0;
            byte seen[256] = { 0 };
            const wfc_sample result = { out, size };
            int output_counts[256] = { 0 };
            const byte result_body = volume ? volume_body : wfc_volume_material(result, output_counts);
            wfc_clusters output_clusters = wfc_find_clusters(result, result_body);
            wfc2_score_clusters(&donor_clusters, donor_box, &output_clusters, target_box, &cluster_scores);
            wfc_free_clusters(&output_clusters);
            for (int i = 0; i < cells; i++) {
                const byte inside = guide_mask && (guide_mask[i] & wfc_prefer_solid);
                guide_intersection += out[i] && inside;
                guide_union += out[i] || inside;
                violations += applied && !wfc_mask_allows(applied[i], out[i]);
                intersect += out[i] && reference[i];
                combined += out[i] || reference[i];
                other_intersect += out[i] && other[i];
                other_combined += out[i] || other[i];
                if (!out[i]) {
                    continue;
                }
                invalid += out[i] > palette.count;
                const int3 p = model_wfc_sample_position(i, size, size);
                const byte side = wfc2_measure_surface(result, p);
                faces += wfc2_measure_popcount(side);
                seen[out[i]] |= side;
                solid++;
                known += wfc2_known_patch(&patterns, result, p);
                for (int k = 1; k < 6; k += 2) {
                    const int3 d = wfc_face_directions[k];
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
            const int3 bounds = wfc_volume_bounds(result).size;
            normal_bounds = float3_add(normal_bounds,
                (float3) { (float) bounds.x / size.x, (float) bounds.y / size.y, (float) bounds.z / size.z });
            occupied += solid;
            memcpy(copy, out, cells);
            int largest;
            components += wfc2_measure_components(copy, size, queue, &largest);
            connected += (double) largest / int_max(solid, 1);
            for (int i = 0; i < cells; i++) {
                copy[i] = out[i] && !reference[i] && other[i];
            }
            wfc2_measure_components(copy, size, queue, &largest);
            donor_chunk += (double) largest / int_max(solid, 1);
            outside += (double) (solid - intersect) / int_max(solid, 1);
            guide_overlap += (double) guide_intersection / int_max(guide_union, 1);
            iou += (double) intersect / int_max(combined, 1);
            other_iou += (double) other_intersect / int_max(other_combined, 1);
            retained += (double) found / int_max(colors, 1);
            placement += distance / int_max(landmarks, 1);
            rough += (double) faces / pow(int_max(solid, 1), 2.0 / 3.0);
            compatible += (double) known / int_max(solid, 1);
            seams += (double) boundaries / int_max(solid, 1);
            byte distinct = 1, distinct_geometry = 1;
            for (int k = 0; k < run; k++) {
                if (!generated[k]) {
                    continue;
                }
                const byte* previous = grids + k * cells;
                int changed_shape = 0, changed_color = 0, combined = 0, shared = 0;
                for (int j = 0; j < cells; j++) {
                    changed_shape += !out[j] != !previous[j];
                    combined += out[j] || previous[j];
                    if (out[j] && previous[j]) {
                        shared++;
                        changed_color += out[j] != previous[j];
                    }
                }
                distinct &= changed_shape || changed_color;
                distinct_geometry &= changed_shape != 0;
                geometry_diversity += (double) changed_shape / int_max(combined, 1);
                color_diversity += (double) changed_color / int_max(shared, 1);
                pairs++;
            }
            unique += distinct;
            unique_geometry += distinct_geometry;
        }
        const int made = int_max(successes, 1);
        zox_log("[wfc2 metrics] %s success=%i attempts=%i collapses=%i fallbacks=%i ms=%.1f peak_wave=%zu "
            "shape=%.3f donor=%.3f retained=%.3f placement=%.3f connected=%.3f roughness=%.3f compatible=%.3f "
            "seams=%.3f unique=%i unique_geometry=%i geometry_diversity=%.3f color_diversity=%.3f", mode == wfc2_shaped ? "Shaped" : "Blend", successes,
            attempts, collapses, fallbacks, ms, bytes, iou / made, other_iou / made, retained / made,
            placement / made, connected / made, rough / made, compatible / made, seams / made, unique, unique_geometry,
            geometry_diversity / int_max(pairs, 1), color_diversity / int_max(pairs, 1));
        zox_log("[wfc2 structure] %s depth=%i box=%ix%ix%i components=%.2f outside_target=%.3f donor_only_mass=%.3f",
            mode == wfc2_shaped ? "Shaped" : "Blend", depth, size.x, size.y, size.z,
            components / made, outside / made, donor_chunk / made);
        zox_log("[wfc2 occupancy] %s voxels=%.0f bounds=%.3f/%.3f/%.3f invalid=%u",
            mode == wfc2_shaped ? "Shaped" : "Blend", occupied / (float) made,
            normal_bounds.x / made, normal_bounds.y / made, normal_bounds.z / made, invalid);
        zox_log("[wfc2 clusters] %s retention=%.3f volume=%.3f proportions=%.3f visibility=%.3f placement_error=%.3f",
            mode == wfc2_shaped ? "Shaped" : "Blend", cluster_scores.retained / made, cluster_scores.volume / made,
            cluster_scores.proportions / made, cluster_scores.visibility / made, cluster_scores.placement / made);
        zox_log("[wfc2 shape mask] %s guide=%i guide_iou=%.4f violations=%i mask_bytes=%i",
            mode == wfc2_shaped ? "Shaped" : "Blend", guide != 0, guide_overlap / made, violations, applied ? cells : 0);
        free(guide_mask);
        free(queue);
        free(other);
        free(reference);
        free(copy);
        free(grids);
    }
    wfc_free_clusters(&donor_clusters);
    wfc_patches_dispose(&patterns);
    free(b);
    free(a);
}
