// Two inputs with overlapping voxel indices, then replace each input independently at a fixed seed.
#define zox_tst_wfc2_count 9
static entity zox_tst_wfc2_models[zox_tst_wfc2_count];

static entity zox_tst_wfc2_sample(ecs* world, int3 size, byte accent, color_rgb color) {
    const entity model = spawn_vox_lods(world, 0, "wfc2_sample", 3, NULL);
    VoxelNode* tree = zox_getm(model, VoxelNode);
    voctree_fill_cube(tree, 3, 1, byte3_zero, int3_to_byte3(size));
    if (accent) {
        set_VoxelNode(tree, 3, (byte3) { 1, 2, size.z - 1 }, 2);
    }
    zox_setv(model, ChunkSize, size);
    ColorRGBs* colors = zox_getm(model, ColorRGBs);
    resize_ColorRGBs(colors, 2);
    colors->value[0] = accent ? (color_rgb) { 220, 220, 220 } : (color_rgb) { 120, 80, 70 };
    colors->value[1] = color;
    if (accent) {
        ColorGlows* glows = zox_getm(model, ColorGlows);
        resize_ColorGlows(glows, 2);
        glows->value[0] = 0;
        glows->value[1] = 45;
    }
    return model;
}

static byte zox_tst_model_wfc2_node_ready(ecs* world) {
    if (!zox_tst_wfc2_models[0]) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const entity shape = zox_tst_wfc2_sample(world, (int3) { 5, 5, 5 }, 0, (color_rgb) { 0 });
        const entity wide = zox_tst_wfc2_sample(world, (int3) { 7, 5, 5 }, 0, (color_rgb) { 0 });
        const entity red = zox_tst_wfc2_sample(world, (int3) { 5, 5, 5 }, 1, (color_rgb) { 255, 0, 0 });
        const entity blue = zox_tst_wfc2_sample(world, (int3) { 5, 5, 5 }, 1, (color_rgb) { 0, 0, 255 });
        const entity wide_red = zox_tst_wfc2_sample(world, (int3) { 7, 5, 5 }, 1, (color_rgb) { 255, 0, 0 });
        const ushort rules = wfc_rule_air_border | wfc_rule_features | wfc_rule_one_piece;
        const entity graph = spawn_model_nodegraph_wfc2(world, 0, "wfc2_test", shape, red, wfc2_shaped, rules, byte3_zero, byte3_zero);
        const entity blend = spawn_model_nodegraph_wfc2(world, 0, "wfc2_blend", shape, red, wfc2_blend, rules,
            byte3_zero, byte3_zero);
        const entity graphs[] = {
            graph,
            graph,
            spawn_model_nodegraph_wfc2(world, 0, "wfc2_wide", wide, red, wfc2_shaped, rules, byte3_zero, byte3_zero),
            spawn_model_nodegraph_wfc2(world, 0, "wfc2_blue", shape, blue, wfc2_shaped, rules, byte3_zero, byte3_zero),
            blend,
            blend,
            spawn_model_nodegraph_wfc2(world, 0, "blend_wide_first", wide, red, wfc2_blend, rules, byte3_zero, byte3_zero),
            spawn_model_nodegraph_wfc2(world, 0, "blend_swapped", red, shape, wfc2_blend, rules, byte3_zero, byte3_zero),
            spawn_model_nodegraph_wfc2(world, 0, "blend_wide_second", shape, wide_red, wfc2_blend, rules,
                byte3_zero, byte3_zero),
        };
        for (int i = 0; i < zox_tst_wfc2_count; i++) {
            const entity model = spawn_vox_lods(world, 0, "wfc2_result", 3, NULL);
            zox_set(model, Seed, { 24 });
            model_graph_run(world, graphs[i], model);
            zox_tst_wfc2_models[i] = model;
        }
        return 0;
    }
    for (int i = 0; i < zox_tst_wfc2_count; i++) {
        if (zox_has(zox_tst_wfc2_models[i], Generating)) {
            zox_tst_waiting = "the WFC2 graph runs";
            return 0;
        }
    }
    return 1;
}

static int zox_tst_wfc2_color(const byte* grid, int3 size, const ColorRGBs* palette, color_rgb color) {
    int count = 0;
    for (int i = 0; i < int3_array_size(size); i++) {
        const byte voxel = grid[i];
        count += voxel && voxel <= palette->length && color_rgb_equals(palette->value[voxel - 1], color);
    }
    return count;
}

static void zox_tst_model_wfc2_node_check(ecs* world) {
    int3 size[zox_tst_wfc2_count];
    byte* grid[zox_tst_wfc2_count];
    const ColorRGBs* palette[zox_tst_wfc2_count];
    for (int i = 0; i < zox_tst_wfc2_count; i++) {
        grid[i] = model_voxels_grid(world, zox_tst_wfc2_models[i], &size[i]);
        palette[i] = zox_get(zox_tst_wfc2_models[i], ColorRGBs);
        for (int j = 0; j < int3_array_size(size[i]); j++) {
            if (grid[i][j] > palette[i]->length) {
                zox_tst_check(0, "result %i has voxel index %i outside its palette", i, grid[i][j]);
                break;
            }
        }
    }
    zox_tst_check(int3_equals(size[0], (int3) { 5, 5, 5 }) && int3_equals(size[2], (int3) { 7, 5, 5 }),
        "changing only the first source must change occupied bounds from 5x5x5 to 7x5x5 (got %i and %i wide)",
        size[0].x, size[2].x);
    zox_tst_check(int3_equals(size[0], size[1]) && !memcmp(grid[0], grid[1], int3_array_size(size[0])),
        "equal sources and seeds must produce equal voxel grids");
    const color_rgb red = { 255, 0, 0 }, blue = { 0, 0, 255 };
    zox_tst_check(zox_tst_wfc2_color(grid[0], size[0], palette[0], red) > 0 &&
        zox_tst_wfc2_color(grid[0], size[0], palette[0], blue) == 0 &&
        zox_tst_wfc2_color(grid[3], size[3], palette[3], blue) > 0 &&
        zox_tst_wfc2_color(grid[3], size[3], palette[3], red) == 0,
        "changing only the second source must change the accent on actual voxels");
    int accent_index = -1;
    for (int i = 0; i < palette[0]->length; i++) {
        if (color_rgb_equals(palette[0]->value[i], red)) {
            accent_index = i;
        }
    }
    const ColorGlows* glows = zox_get(zox_tst_wfc2_models[0], ColorGlows);
    zox_tst_check(accent_index >= 0 && glows && accent_index < glows->length && glows->value[accent_index] == 45,
        "remapping the accent must preserve its glow");
    const int blend_cells = int3_array_size(size[4]);
    zox_tst_check(blend_cells && int3_equals(size[4], size[5]) && !memcmp(grid[4], grid[5], blend_cells),
        "Blend must be deterministic at a fixed seed");
    zox_tst_check(blend_cells && int3_equals(size[4], size[7]) && !memcmp(grid[4], grid[7], blend_cells),
        "swapping the Blend pins must preserve the seeded grid");
    const color_rgb first_color = { 120, 80, 70 }, second_color = { 220, 220, 220 };
    zox_tst_check(zox_tst_wfc2_color(grid[4], size[4], palette[4], first_color) &&
        zox_tst_wfc2_color(grid[4], size[4], palette[4], second_color),
        "Blend output must contain voxels from both input palettes");
    zox_tst_check(size[4].x == 5 && size[6].x == 6 && size[8].x == 6,
        "widening either Blend source by 2 must widen the result by 1 (got %i, %i, %i)",
        size[4].x, size[6].x, size[8].x);
    for (int i = 0; i < zox_tst_wfc2_count; i++) {
        free(grid[i]);
    }
}

// Compare the target and output on the same resampled grid.
static int zox_tst_wfc2_extra(const byte* output, const byte* target, int cells) {
    int extra = 0;
    for (int i = 0; i < cells; i++) {
        extra += output[i] && !target[i];
    }
    return extra;
}

static void zox_tst_wfc2_cluster_check(void) {
    const int3 size = { 16, 16, 16 }, detail_size = { 10, 12, 10 };
    byte shape[16 * 16 * 16] = { 0 }, detail[10 * 12 * 10] = { 0 }, out[sizeof(shape)];
    zox_tst_pw_box(shape, size, (int3) { 3, 0, 3 }, (int3) { 12, 15, 12 }, 1);
    zox_tst_pw_box(detail, detail_size, (int3) { 2, 1, 2 }, (int3) { 7, 5, 7 }, 2);
    zox_tst_pw_box(detail, detail_size, (int3) { 3, 6, 4 }, (int3) { 6, 9, 5 }, 3);
    zox_tst_pw_box(detail, detail_size, (int3) { 1, 3, 4 }, (int3) { 1, 3, 4 }, 3);
    zox_tst_pw_box(detail, detail_size, (int3) { 0, 9, 0 }, (int3) { 0, 10, 0 }, 4);
    const wfc_sample first = { shape, size }, second = { detail, detail_size };
    for (byte mode = wfc2_blend; mode <= wfc2_shaped; mode++) {
        wfc_palette palette = { .colors = { { 40, 60, 80 }, { 200, 205, 205 }, { 180, 50, 90 }, { 3, 3, 3 } }, .count = 4 };
        const byte body = model_wfc_volume_material(first, second, mode, &palette);
        const ushort rules = wfc_rule_air_border | wfc_rule_features | wfc_rule_one_piece | wfc_rule_target_volume;
        wfc_measurement metrics = { 0 };
        const byte made = model_wfc_generate_pair(first, second, out, size, 23, rules, mode, &palette, &metrics);
        int top = 0, detached = 0;
        for (int i = 0; i < int3_array_size(size); i++) {
            if (out[i] == body) {
                top = int_max(top, i / size.x % size.y);
            }
            detached += out[i] == 4;
        }
        wfc_clusters clusters = wfc_find_clusters((wfc_sample) { out, size }, body);
        int features = 0;
        byte raised = 0;
        for (int i = 0; i < clusters.count; i++) {
            const wfc_cluster* feature = clusters.items + i;
            features += feature->material == 3 && feature->visible;
            raised |= feature->material == 3 && feature->high.y > top && feature->volume > 1;
        }
        wfc_free_clusters(&clusters);
        zox_tst_check(made && metrics.collapses && !metrics.fallbacks && features == 2 && raised && !detached,
            "mode %i should preserve two separate visible clusters, raise the relief and exclude the detached donor group",
            mode);
    }
}

static void zox_tst_wfc2_volume_check(ecs* world) {
    (void) world;
    const int3 sample_size = { 8, 8, 8 };
    byte shape[512] = { 0 }, detail[512];
    memset(detail, 2, sizeof(detail));
    for (int z = 2; z < 6; z++)
    for (int y = 2; y < 6; y++)
    for (int x = 2; x < 6; x++) {
        shape[x + (y + z * 8) * 8] = 1;
    }
    detail[4 + (4 + 7 * 8) * 8] = 3;
    const wfc_sample first = { shape, sample_size }, second = { detail, sample_size };

    for (int length = 8; length <= 64; length *= 2) {
        const int3 size = int3_single(length);
        const int cells = int3_array_size(size);
        byte* reference = model_wfc_resample(first, size);
        byte* donor = model_wfc_resample(second, size);
        byte* out = malloc(cells);
        byte* repeated = malloc(cells);
        const int outside = zox_tst_wfc2_extra(donor, reference, cells);
        zox_tst_check(outside > cells / 2, "the donor control must fail the target occupancy check at %i", length);
        for (byte mode = wfc2_blend; mode <= wfc2_shaped; mode++) {
            wfc_palette palette = { .colors = { { 50, 80, 100 }, { 220, 220, 220 }, { 225, 20, 20 } }, .count = 3 };
            const ushort rules = wfc_rule_air_border | wfc_rule_features | wfc_rule_one_piece | wfc_rule_target_volume;
            wfc_measurement metrics = { 0 };
            const byte made = model_wfc_generate_pair(first, second, out, size, 23, rules, mode, &palette, &metrics);
            const byte again = model_wfc_generate_pair(first, second, repeated, size, 23, rules, mode, &palette, NULL);
            int missing = 0, invalid = 0, accents = 0;
            for (int i = 0; i < cells; i++) {
                missing += reference[i] && !out[i];
                invalid += out[i] > palette.count;
                accents += out[i] == 3;
            }
            zox_tst_check(made && metrics.collapses && !metrics.fallbacks && again && !memcmp(out, repeated, cells),
                "target-volume mode %i failed a seeded collapse at %i", mode, length);
            zox_tst_check(!missing && !invalid && accents && zox_tst_wfc2_extra(out, reference, cells) < outside / 8,
                "target-volume mode %i copied the donor bulk or lost the target or accent at %i", mode, length);
        }
        free(repeated);
        free(out);
        free(donor);
        free(reference);
    }
    const byte empty[512] = { 0 };
    byte out[512];
    memset(out, 255, sizeof(out));
    wfc_palette palette = { .count = 3 };
    wfc_measurement metrics = { 0 };
    const byte made = model_wfc_generate_pair((wfc_sample) { empty, sample_size }, second, out, sample_size, 23,
        wfc_rule_target_volume, wfc2_shaped, &palette, &metrics);
    zox_tst_check(!made && !metrics.attempts && !memcmp(out, empty, sizeof(out)),
        "an empty target must fail without a collapse or stale output");

    // Three pinned islands cannot satisfy the single-piece acceptance rule.
    const byte islands[] = { 1, 0, 1, 0, 1 };
    const int3 island_size = { 5, 1, 1 };
    const wfc_sample sample = { islands, island_size };
    const wfc_sample samples[] = { sample, sample, sample };
    metrics = (wfc_measurement) { 0 };
    const byte relaxed = wfc_generate_samples(samples, 3, out, island_size, 23, wfc_rule_air_border | wfc_rule_one_piece,
        (int3) { 2, 2, 2 }, wfc_guide_accents | wfc_guide_volume, &metrics);
    zox_tst_check(relaxed && metrics.fallbacks == 1 && metrics.attempts > 1 && !memcmp(out, islands, sizeof(islands)),
        "a relaxed result must report the fallback that accepted the disconnected islands");
    zox_tst_wfc2_cluster_check();
}
