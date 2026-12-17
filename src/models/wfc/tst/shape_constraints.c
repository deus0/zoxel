static void zox_tst_wfc_shape_constraints_check(ecs* world) {
    const entity outer = spawn_shape3_box(world, (byte3) { 4, 4, 4 }, byte3_single(8));
    const entity hole = spawn_shape3_box(world, (byte3) { 7, 7, 7 }, byte3_single(2));
    const entity solid = spawn_shape3_subtraction(world, outer, hole);
    const entity inputs[] = { outer, outer, hole, solid };
    for (int depth = 4; depth <= 6; depth++) {
        const int length = 1 << depth;
        const int3 size = int3_single(length);
        const int cells = int3_array_size(size);
        byte* mask = model_wfc_raster_mask(world, inputs, size);
        int required = 0, blocked = 0;
        for (int i = 0; i < cells; i++) {
            required += (mask[i] & wfc_required) != 0;
            blocked += (mask[i] & wfc_blocked) != 0;
        }
        zox_tst_check(required == 504 * (cells / 4096) && blocked + required == cells,
            "combined shape modes misrasterized the hollow cube at depth [%i]", depth);
        if (depth == 4) {
            byte source[4096], out[4096];
            for (int i = 0; i < cells; i++) {
                source[i] = (mask[i] & wfc_required) != 0;
            }
            const wfc_sample sample = { source, size };
            const ushort rules = wfc_rule_air_border;
            const int3 patch = { 2, 2, 2 };
            const byte made = wfc_generate_masked(&sample, 1, out, size, 23, rules, patch, 0, NULL, mask);
            zox_tst_check(made && !memcmp(out, source, cells), "single-input WFC violated a hard constraint");
            // The solid target extends outside the containment cube. The donor
            // adds a second material on one side of a smaller body.
            byte target[4096], donor[4096];
            memset(target, 1, sizeof(target));
            memset(donor, 0, sizeof(donor));
            for (int z = 3; z < 13; z++)
            for (int y = 3; y < 13; y++)
            for (int x = 5; x < 11; x++) {
                donor[x + 16 * (y + 16 * z)] = z == 12 && x >= 7 && x <= 8 ? 3 : 2;
            }
            for (byte mode = wfc2_blend; mode <= wfc2_shaped; mode++) {
                wfc_palette palette = { .colors = { { 60, 90, 120 }, { 220, 90, 60 }, { 20, 60, 220 } }, .count = 3 };
                wfc_measurement metrics = { 0 };
                const byte result = model_wfc_generate_pair_masked((wfc_sample) { target, size }, (wfc_sample) { donor, size }, out, size,
                    23, rules | wfc_rule_target_volume, mode, &palette, &metrics, mask);
                zox_tst_check(result && metrics.collapses && wfc_mask_accepts(mask, out, cells),
                    "WFC2 mode [%i] lost the contained shell or filled the cavity", mode);
                wfc_palette hierarchical = { .colors = { { 60, 90, 120 }, { 220, 90, 60 }, { 20, 60, 220 } }, .count = 3 };
                const byte refined = model_wfc_generate_pair_configured((wfc_sample) { target, size }, (wfc_sample) { donor, size },
                    out, size, 23, rules | wfc_rule_target_volume, mode, &hierarchical, NULL, mask,
                    (wfc_feature_settings) { 0 }, (wfc_hierarchy_settings) { 2, 2, 75, 35 });
                zox_tst_check(refined && wfc_mask_accepts(mask, out, cells),
                    "hierarchical WFC2 mode [%i] must keep the contained shell and cavity", mode);
            }
            int first_required = 0;
            while (first_required < cells && !(mask[first_required] & wfc_required)) {
                first_required++;
            }
            if (first_required == cells) {
                free(mask);
                break;
            }
            mask[first_required] |= wfc_blocked;
            wfc_measurement metrics = { 0 };
            zox_tst_check(!wfc_generate_masked(&sample, 1, out, size, 23, rules, patch, 0, &metrics, mask) &&
                !metrics.attempts, "contradictory hard constraints should fail before collapse");
        }
        free(mask);
    }
    const Shape3Bounds bounds = shape3_bounds(world, outer);
    zox_tst_check(int3_equals(bounds.lower, int3_single(4)) && int3_equals(bounds.upper, int3_single(12)),
        "drawing at several depths changed the shared shape");
    zox_delete(solid);
    zox_delete(hole);
    zox_delete(outer);
}
