// tst: colors_oklch, OKLCH and colour entities (fun/oklch.c, ins/color.c), no game
//  - sRGB to OKLCH and back within a step (greys, primaries, earth tones)
//  - out of gamut (a chroma no screen shows) comes back a colour of its lightness and hue (chroma lowered)
//  - themes: an owner's theme its child, 36 colours found by harmony, lightness and chroma tags, 5 by rarity; one seed the same
//    theme; a complement's hue across from the base's, a light one lighter than a dark one; temperatures warm for
//    orange, cool for blue; its links (darker, base) to the colours of those tags
//  - run: bash bsh/tst.sh colors_oklch
entity zox_tst_oklch_owner = 0, zox_tst_oklch_owner2 = 0;

byte zox_tst_colors_oklch_ready(ecs* world) {
    if (!zox_tst_oklch_owner) {
        zox_tst_oklch_owner = zox_new();
        zox_tst_oklch_owner2 = zox_new();
        spawn_color_theme(world, zox_tst_oklch_owner, 11);
        spawn_color_theme(world, zox_tst_oklch_owner2, 11);
        return 0;
    }
    return 1;
}

static inline int zox_tst_oklch_error(const color_rgb a, const color_rgb b) {
    const int r = abs((int) a.r - (int) b.r), g = abs((int) a.g - (int) b.g), bl = abs((int) a.b - (int) b.b);
    return r > g ? (r > bl ? r : bl) : (g > bl ? g : bl);
}

static inline float zox_tst_hue_gap(float a, float b) {
    const float d = fabsf(a - b);
    return d > 180 ? 360 - d : d;
}

void zox_tst_colors_oklch_check(ecs* world) {
    const color_rgb samples[] = { { 0, 0, 0 }, { 255, 255, 255 }, { 128, 128, 128 }, { 255, 0, 0 }, { 0, 255, 0 },
        { 0, 0, 255 }, { 120, 80, 50 }, { 200, 180, 120 }, { 40, 140, 50 } };
    int worst = 0;
    for (int i = 0; i < (int) (sizeof(samples) / sizeof(samples[0])); i++) {
        const int error = zox_tst_oklch_error(samples[i], oklch_to_color_rgb(color_rgb_to_oklch(samples[i])));
        worst = error > worst ? error : worst;
    }
    zox_log("[tst] [metric] colors_oklch round trip worst [%i]", worst);
    zox_tst_check(worst <= 1, "sRGB to OKLCH and back is off by [%i]", worst);
    // a chroma past any screen's: a colour still, its hue and lightness near
    const float3 wild = { 0.7f, 0.5f, 150 };
    const float3 back = color_rgb_to_oklch(oklch_to_color_rgb(wild));
    zox_tst_check(fabsf(back.x - wild.x) < 0.03f && zox_tst_hue_gap(back.z, wild.z) < 6,
        "out of gamut [0.7 0.5 150] came back [%.2f %.2f %.0f]", back.x, back.y, back.z);
    // themes
    const entity theme = zox_get_child_by_id(world, zox_tst_oklch_owner, zox_id(ColorTheme));
    entity colors[64];
    const uint count = zox_valid(theme) ? zox_get_children(world, theme, colors, 64) : 0;
    zox_tst_check(count == 41, "the theme has [%i] colours, wants 41 (36, 5 rarities)", count);
    // rarities: each its own colour, the rarer the more vivid
    float last_chroma = -1;
    byte ladder = 1;
    for (byte r = 0; r < 5; r++) {
        const float3 lch = color_rgb_to_oklch(color_to_color_rgb(rarity_color(world, zox_tst_oklch_owner, r, color_black)));
        ladder &= lch.y > last_chroma;
        last_chroma = lch.y;
    }
    zox_tst_check(ladder, "rarity colours aren't more vivid as they're rarer");
    int differ = 0;
    const entity h[6] = { zox_id(ColorBase), zox_id(ColorAnalogous), zox_id(ColorComplement), zox_id(ColorSplit),
        zox_id(ColorTriadic), zox_id(ColorNeutral) };
    for (int i = 0; i < 6; i++) {
        const color a = find_color(world, zox_tst_oklch_owner, h[i], zox_id(ColorMid), zox_id(ColorVivid), color_black);
        const color b = find_color(world, zox_tst_oklch_owner2, h[i], zox_id(ColorMid), zox_id(ColorVivid), color_black);
        differ += memcmp(&a, &b, sizeof(color)) != 0;
    }
    zox_tst_check(!differ, "one seed made [%i] colours otherwise", differ);
    const float3 base = color_rgb_to_oklch(color_to_color_rgb(find_color(world, zox_tst_oklch_owner, zox_id(ColorBase),
        zox_id(ColorMid), zox_id(ColorVivid), color_black)));
    const float3 complement = color_rgb_to_oklch(color_to_color_rgb(find_color(world, zox_tst_oklch_owner,
        zox_id(ColorComplement), zox_id(ColorMid), zox_id(ColorVivid), color_black)));
    const float gap = zox_tst_hue_gap(base.z, complement.z);
    zox_log("[tst] [metric] colors_oklch complement hue [%.0f] from its base's, wants 180", gap);
    zox_tst_check(gap > 160, "the complement's hue is [%.0f] from the base's, wants about 180", gap);
    const float3 dark = color_rgb_to_oklch(color_to_color_rgb(find_color(world, zox_tst_oklch_owner, zox_id(ColorBase),
        zox_id(ColorDark), zox_id(ColorMuted), color_black)));
    const float3 light = color_rgb_to_oklch(color_to_color_rgb(find_color(world, zox_tst_oklch_owner, zox_id(ColorBase),
        zox_id(ColorLight), zox_id(ColorMuted), color_black)));
    zox_tst_check(light.x > dark.x + 0.3f, "light [%.2f] isn't well over dark [%.2f]", light.x, dark.x);
    const float warm = oklch_temperature(color_rgb_to_oklch((color_rgb) { 230, 130, 40 }));
    const float cool = oklch_temperature(color_rgb_to_oklch((color_rgb) { 40, 90, 220 }));
    zox_log("[tst] [metric] colors_oklch temperature orange [%.2f] blue [%.2f]", warm, cool);
    zox_tst_check(warm > 0.5f && cool < -0.5f, "orange's temperature [%.2f], blue's [%.2f]", warm, cool);
    // links: a mid's darker is the dark of its harmony and chroma, its base's the base's
    const entity mid = find_color_entity(world, zox_tst_oklch_owner, zox_id(ColorComplement), zox_id(ColorMid), zox_id(ColorVivid));
    const entity darker = zox_get_link(world, mid, ColorDarkerLink);
    zox_tst_check(darker && darker == find_color_entity(world, zox_tst_oklch_owner, zox_id(ColorComplement), zox_id(ColorDark),
        zox_id(ColorVivid)), "a complement mid's darker link isn't its dark");
    zox_tst_check(zox_get_link(world, mid, ColorBaseLink) == find_color_entity(world, zox_tst_oklch_owner, zox_id(ColorBase),
        zox_id(ColorMid), zox_id(ColorVivid)), "a complement mid's base link isn't the base mid");
    zox_delete(zox_tst_oklch_owner2);
    zox_delete(zox_tst_oklch_owner);
}
