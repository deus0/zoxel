// tst: colors_themes, realms' themes far apart: 12 seeds (near ones too: 1 to 12), each pair's colours compared tag
//  for tag (their OKLab distance, a just seen difference ~0.02), the closest pair still far, the mean farther
//  - and each theme sane: dark under mid under light, vivid more chroma than muted, neutral near grey
//  - run: bash bsh/tst.sh colors_themes
// tool: color_themes, the themes as a grid (bsh/tools/color_themes.sh, its module's folder): a
//  row a seed, a block a harmony (base, analogous, complement, split, triadic, neutral), in it dark mid light down,
//  muted then vivid across
#define zox_tst_themes_count 12
entity zox_tst_themes[zox_tst_themes_count];

byte zox_tst_colors_themes_ready(ecs* world) {
    if (!zox_tst_themes[0]) {
        for (int i = 0; i < zox_tst_themes_count; i++) {
            zox_tst_themes[i] = spawn_color_theme(world, zox_new(), i + 1);
        }
        return 0;
    }
    return 1;
}

// a theme's colour by its grid place: harmony 0 to 5, lightness 0 to 2, chroma 0 to 1
static inline float3 zox_tst_theme_lch(ecs* world, entity theme, byte h, byte l, byte c) {
    const color value = find_color(world, theme, color_harmony_tag(world, h), color_lightness_tag(world, l),
        color_chroma_tag(world, c), color_black);
    return color_rgb_to_oklch(color_to_color_rgb(value));
}

static inline float zox_tst_oklab_distance(const float3 a, const float3 b) {
    const float ha = a.z / 57.29577951f, hb = b.z / 57.29577951f;
    const float da = a.y * cosf(ha) - b.y * cosf(hb), db = a.y * sinf(ha) - b.y * sinf(hb);
    return sqrtf((a.x - b.x) * (a.x - b.x) + da * da + db * db);
}

void zox_tst_colors_themes_check(ecs* world) {
    float closest = 1, sum = 0;
    int pairs = 0, closest_a = 0, closest_b = 0;
    for (int a = 0; a < zox_tst_themes_count; a++) for (int b = a + 1; b < zox_tst_themes_count; b++) {
        float distance = 0;
        for (byte h = 0; h < 6; h++) for (byte l = 0; l < 3; l++) for (byte c = 0; c < 2; c++) {
            distance += zox_tst_oklab_distance(zox_tst_theme_lch(world, zox_tst_themes[a], h, l, c),
                zox_tst_theme_lch(world, zox_tst_themes[b], h, l, c));
        }
        distance /= 36;
        sum += distance;
        pairs++;
        if (distance < closest) {
            closest = distance;
            closest_a = a + 1;
            closest_b = b + 1;
        }
    }
    zox_log("[tst] [metric] colors_themes closest pair seeds [%i] [%i] at [%.3f], mean [%.3f]", closest_a, closest_b,
        closest, sum / pairs);
    zox_tst_check(closest > 0.06f, "themes of seeds [%i] and [%i] are [%.3f] apart, wants over 0.06", closest_a, closest_b, closest);
    zox_tst_check(sum / pairs > 0.12f, "themes are a mean [%.3f] apart, wants over 0.12", sum / pairs);
    int bad = 0;
    for (int i = 0; i < zox_tst_themes_count; i++) for (byte h = 0; h < 6; h++) for (byte c = 0; c < 2; c++) {
        const float3 dark = zox_tst_theme_lch(world, zox_tst_themes[i], h, 0, c);
        const float3 mid = zox_tst_theme_lch(world, zox_tst_themes[i], h, 1, c);
        const float3 light = zox_tst_theme_lch(world, zox_tst_themes[i], h, 2, c);
        bad += !(dark.x < mid.x && mid.x < light.x);
    }
    zox_tst_check(!bad, "[%i] of the themes' ramps aren't dark under mid under light", bad);
    int dull = 0, coloured = 0;
    for (int i = 0; i < zox_tst_themes_count; i++) for (byte h = 0; h < 5; h++) {
        dull += zox_tst_theme_lch(world, zox_tst_themes[i], h, 1, 1).y <= zox_tst_theme_lch(world, zox_tst_themes[i], h, 1, 0).y;
    }
    for (int i = 0; i < zox_tst_themes_count; i++) {
        coloured += zox_tst_theme_lch(world, zox_tst_themes[i], 5, 1, 1).y > 0.06f;
    }
    zox_tst_check(!dull, "[%i] vivid colours have no more chroma than their muted", dull);
    zox_tst_check(!coloured, "[%i] neutrals aren't near grey", coloured);
}

// the grid: a row a theme, its 6 harmony blocks (2 across, 3 down), cells of 20 pixels, gaps between
void zox_tst_color_themes_tool_check(ecs* world) {
    const int cell = 20, gap = 6;
    const int block = cell * 2 + gap, row = cell * 3 + gap;
    const int2 size = { gap + block * 6, gap + row * zox_tst_themes_count };
    byte* rgb = malloc((size_t) size.x * size.y * 3);
    memset(rgb, 24, (size_t) size.x * size.y * 3);
    for (int i = 0; i < zox_tst_themes_count; i++) for (byte h = 0; h < 6; h++)
        for (byte l = 0; l < 3; l++) for (byte c = 0; c < 2; c++) {
        const color_rgb value = oklch_to_color_rgb(zox_tst_theme_lch(world, zox_tst_themes[i], h, l, c));
        const int x0 = gap + h * block + c * cell, y0 = gap + i * row + (2 - l) * cell;
        for (int y = 0; y < cell; y++) for (int x = 0; x < cell; x++) {
            byte* p = &rgb[((size_t) (y0 + y) * size.x + x0 + x) * 3];
            p[0] = value.r; p[1] = value.g; p[2] = value.b;
        }
    }
    zox_save_bmp(zox_tst_path("color_themes.bmp"), rgb, size);
    free(rgb);
    zox_log("[tst] color_themes [%i] themes in [%s]", zox_tst_themes_count, zox_tst_path("color_themes.bmp"));
}
