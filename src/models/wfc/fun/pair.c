// Merge the colours actually referenced by the samples. Voxel zero stays air.
typedef struct {
    color_rgb colors[255];
    byte glows[255];
    int count;
} wfc_palette;

static byte wfc_palette_index(wfc_palette* palette, color_rgb color, byte glow) {
    for (int i = 0; i < palette->count; i++) {
        if (color_rgb_equals(palette->colors[i], color) && palette->glows[i] == glow) {
            return i + 1;
        }
    }
    if (palette->count == 255) {
        return 0;
    }
    palette->colors[palette->count] = color;
    palette->glows[palette->count] = glow;
    return ++palette->count;
}

static byte model_wfc_volume_material(wfc_sample first, wfc_sample second, byte mode, wfc_palette* palette) {
    int first_counts[256] = { 0 }, second_counts[256] = { 0 };
    const byte donor = wfc_volume_material(second, second_counts);
    const byte shape = wfc_volume_material(first, first_counts);
    if (!donor || !shape) {
        return 0;
    }
    if (mode != wfc2_blend) {
        return donor;
    }
    const color_rgb a = palette->colors[shape - 1], b = palette->colors[donor - 1];
    const color_rgb blended = { (a.r + b.r * 3) / 4, (a.g + b.g * 3) / 4, (a.b + b.b * 3) / 4 };
    const byte glow = (palette->glows[shape - 1] + palette->glows[donor - 1] * 3) / 4;
    const byte index = wfc_palette_index(palette, blended, glow);
    return index ? index : donor;
}

static byte model_wfc_generate_pair_configured(wfc_sample first, wfc_sample second, byte* grid, int3 size, uint seed,
    ushort rules, byte mode, wfc_palette* palette, wfc_measurement* metrics, const byte* mask, wfc_feature_settings settings,
    wfc_hierarchy_settings hierarchy)
{
    if (rules & wfc_rule_target_volume) {
        const byte material = model_wfc_volume_material(first, second, mode, palette);
        return wfc_volume_generate(first, second, grid, size, seed, rules, material, mode, metrics, mask, settings, hierarchy);
    }
    byte* first_scaled = NULL;
    byte* second_scaled = NULL;
    byte* guide;
    int3 guide_size = first.size;
    if (mode == wfc2_shaped) {
        guide = model_wfc_guide(first, second);
        rules |= wfc_rule_shaped;
    } else {
        first_scaled = model_wfc_resample(first, size);
        second_scaled = model_wfc_resample(second, size);
        first = (wfc_sample) { first_scaled, size };
        second = (wfc_sample) { second_scaled, size };
        guide_size = size;
        guide = model_wfc_blend(first_scaled, second_scaled, size, seed);
    }
    const wfc_sample samples[] = { { guide, guide_size }, first, second };
    if (rules & wfc_rule_features) {
        rules |= wfc_rule_shaped;
    }
    const int3 patch = mode == wfc2_shaped ? (int3) { 2, 2, 2 } : wfc_patch_size;
    const byte made = wfc_generate_hierarchical(samples, 3, grid, size, seed, rules, patch, mode == wfc2_shaped, metrics,
        mask, settings, hierarchy);
    free(first_scaled);
    free(second_scaled);
    free(guide);
    return made;
}


#ifdef zox_tests
static byte model_wfc_generate_pair_masked(wfc_sample first, wfc_sample second, byte* grid, int3 size, uint seed,
    ushort rules, byte mode, wfc_palette* palette, wfc_measurement* metrics, const byte* mask)
{
    return model_wfc_generate_pair_configured(first, second, grid, size, seed, rules, mode, palette, metrics, mask,
        (wfc_feature_settings) { 0 }, (wfc_hierarchy_settings) { 0 });
}

static byte model_wfc_generate_pair(wfc_sample first, wfc_sample second, byte* grid, int3 size, uint seed,
    ushort rules, byte mode, wfc_palette* palette, wfc_measurement* metrics)
{
    return model_wfc_generate_pair_masked(first, second, grid, size, seed, rules, mode, palette, metrics, NULL);
}
#endif
