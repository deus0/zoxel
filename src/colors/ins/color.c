// colour themes (doc/plans/colors.md): an owner's (a realm's) theme, its child, made from one seed; its colours its
//  children, every harmony (ColorBase, ColorComplement..) at every lightness (ColorDark, Mid, Light) and chroma
//  (ColorMuted, ColorVivid), made in OKLCH; art finds one by its tags (find_color), no colour hand set
//  - each keeps its OKLCH (ColorLCH) and its temperature (ColorTemperature: -1 cool, 1 warm, 0 grey) to pick by, and
//    links to its relations: darker and lighter (its shade and highlight), its other chroma, its base's, and those it
//    goes with (ColorMatchLinks), a block's second and third colours
//  - dark leans cool and light warm (its hue shifted toward blue or yellow, as painters' ramps), a theme its own chroma
//    (some realms muted)
//  - and a colour a rarity (core's Common..Legendary tags, rarity_color): each its own hue, the rarer the more vivid and
//    bright, so a realm's rare things are known by their colour at a glance
entity prefab_color_theme, prefab_color;

entity spawn_prefab_color_theme(ecs* world) {
    zox_prefab();
    zox_prefab_name("color_theme");
    zox_add(e, ColorTheme);
    zox_setv(e, Seed, 0);
    return e;
}

entity spawn_prefab_color(ecs* world) {
    zox_prefab();
    zox_prefab_name("color");
    zox_add(e, ColorEntity);
    zox_setv(e, Color, color_white);
    zox_setv(e, ColorLCH, ((float3) { 1, 0, 0 }));
    zox_setv(e, ColorTemperature, 0);
    return e;
}

static inline float color_random(uint* random) {
    return (noise_rand(random) % 10001) / 10000.0f;
}

// -1 cool (blue, ~240) to 1 warm (orange, ~60), a grey's 0
static inline float oklch_temperature(const float3 lch) {
    const float warmth = cosf((lch.z - 60) / 57.29577951f);
    return warmth * (lch.y > 0.1f ? 1 : lch.y / 0.1f);
}

// the harmonies' hues from the base (two choices: the theme picks one), the lightnesses' and chromas' ranges
const float color_harmony_hues[6][2] = { { 0, 0 }, { 30, -30 }, { 180, 180 }, { 150, 210 }, { 120, 240 }, { 0, 0 } };
const float2 color_lightness_ranges[3] = { { 0.24f, 0.34f }, { 0.46f, 0.6f }, { 0.72f, 0.86f } };
const float2 color_chroma_ranges[2] = { { 0.03f, 0.07f }, { 0.12f, 0.19f } };

static inline entity color_harmony_tag(ecs* world, byte i) {
    const entity tags[6] = { zox_id(ColorBase), zox_id(ColorAnalogous), zox_id(ColorComplement), zox_id(ColorSplit),
        zox_id(ColorTriadic), zox_id(ColorNeutral) };
    return tags[i];
}

static inline entity color_lightness_tag(ecs* world, byte i) {
    const entity tags[3] = { zox_id(ColorDark), zox_id(ColorMid), zox_id(ColorLight) };
    return tags[i];
}

static inline entity color_chroma_tag(ecs* world, byte i) {
    const entity tags[2] = { zox_id(ColorMuted), zox_id(ColorVivid) };
    return tags[i];
}

// one theme colour, from the theme's base hue and chroma scale
static inline float3 make_theme_lch(uint* random, float base_hue, float chroma_scale, float lightness_shift,
    byte side, byte harmony, byte lightness, byte chroma)
{
    float hue = base_hue + color_harmony_hues[harmony][side] + (color_random(random) - 0.5f) * 16;
    const float2 l = color_lightness_ranges[lightness], c = color_chroma_ranges[chroma];
    float3 lch = { l.x + (l.y - l.x) * color_random(random) + lightness_shift,
        (c.x + (c.y - c.x) * color_random(random)) * chroma_scale, hue_wrap(hue) };
    if (harmony == 5) {
        lch.y *= 0.2f;    // neutral: a tint
    }
    if (lightness == 0) {
        lch.z = hue_toward(lch.z, 265, 12);   // shadows cool
    } else if (lightness == 2) {
        lch.z = hue_toward(lch.z, 95, 10);    // highlights warm
    }
    return lch;
}

// a theme's colour: its tags, its colour from lch, its OKLCH and temperature kept
entity spawn_theme_color(ecs* world, entity theme, byte harmony, byte lightness, byte chroma, const float3 lch) {
    zox_instance(prefab_color);
    zox_add_id(e, color_harmony_tag(world, harmony));
    zox_add_id(e, color_lightness_tag(world, lightness));
    zox_add_id(e, color_chroma_tag(world, chroma));
    zox_setv(e, Color, color_rgb_to_color(oklch_to_color_rgb(lch)));
    zox_setv(e, ColorLCH, lch);
    zox_setv(e, ColorTemperature, oklch_temperature(lch));
    zox_set_parent(world, e, theme);
    return e;
}

// the rarities' lightness, and how much of its hue's most chroma (on screen) each takes: common dull to legendary
//  vivid and bright
const float color_rarity_lightness[5] = { 0.62f, 0.66f, 0.68f, 0.7f, 0.8f };
const float color_rarity_chroma[5] = { 0.15f, 0.5f, 0.7f, 0.85f, 1 };

// the most chroma a hue keeps on screen at a lightness (searched, out of gamut colours lose it)
static inline float oklch_max_chroma(float lightness, float hue) {
    float low = 0, high = 0.4f;
    for (byte i = 0; i < 12; i++) {
        const float mid = (low + high) * 0.5f, kept = color_rgb_to_oklch(oklch_to_color_rgb((float3) { lightness, mid, hue })).y;
        if (kept >= mid * 0.97f) {
            low = mid;
        } else {
            high = mid;
        }
    }
    return low;
}

// the theme's rarity colours, each tagged its rarity (rarity_tag): 5 hues 72 apart from a seeded one, the one with the
//  most chroma on screen the rarest's, so each rarity's more vivid than the last for any theme
static void spawn_theme_rarity_colors(ecs* world, entity theme, uint* random) {
    const float start = color_random(random) * 360;
    float hues[5], most[5];
    for (byte i = 0; i < 5; i++) {
        hues[i] = hue_wrap(start + i * 72);
        most[i] = oklch_max_chroma(0.7f, hues[i]);
    }
    for (byte i = 1; i < 5; i++) for (byte j = i; j > 0 && most[j - 1] > most[j]; j--) {
        const float h = hues[j]; hues[j] = hues[j - 1]; hues[j - 1] = h;
        const float m = most[j]; most[j] = most[j - 1]; most[j - 1] = m;
    }
    float3 lchs[5];
    for (byte r = 0; r < 5; r++) {
        const float l = color_rarity_lightness[r];
        lchs[r] = (float3) { l, oklch_max_chroma(l, hues[r]) * color_rarity_chroma[r], hues[r] };
    }
    for (sbyte r = 3; r >= 0; r--) {
        lchs[r].y = fminf(lchs[r].y, lchs[r + 1].y * 0.85f);   // below the rarer's
    }
    for (byte r = 0; r < 5; r++) {
        zox_instance(prefab_color);
        zox_add_id(e, rarity_tag(r));
        zox_setv(e, Color, color_rgb_to_color(oklch_to_color_rgb(lchs[r])));
        zox_setv(e, ColorLCH, lchs[r]);
        zox_setv(e, ColorTemperature, oklch_temperature(lchs[r]));
        zox_set_parent(world, e, theme);
    }
}

// degrees between two hues, 0 to 180
static inline float hues_apart(float a, float b) {
    const float d = fabsf(a - b);
    return d > 180 ? 360 - d : d;
}

// each colour linked to those it goes with (ColorMatchLinks): vivid ones across the wheel from it, darker or lighter
//  than it; a neutral, with no hue to speak of, goes with any
//  - lchs: theirs, as made: a system's not in them yet (deferred)
static void link_theme_matches(ecs* world, entity made[6][3][2], float3 lchs[6][3][2]) {
    for (byte h = 0; h < 6; h++) for (byte l = 0; l < 3; l++) for (byte c = 0; c < 2; c++) {
        for (byte h2 = 0; h2 < 5; h2++) for (byte l2 = 0; l2 < 3; l2++) {
            if (l2 != l && (h == 5 || hues_apart(lchs[h][l][c].z, lchs[h2][l2][1].z) >= 75)) {
                zox_link(world, made[h][l][c], ColorMatchLinks, made[h2][l2][1]);
            }
        }
    }
}

// owner's theme (its child), made now from seed, its old one gone
entity spawn_color_theme(ecs* world, entity owner, lint seed) {
    const entity old = zox_get_child_by_id(world, owner, zox_id(ColorTheme));
    if (zox_valid(old)) {
        zox_delete(old);
    }
    zox_instance(prefab_color_theme);
    zox_setv(e, Seed, seed);
    zox_set_parent(world, e, owner);
    uint random = (uint) seed ^ 0x2545f491u;
    noise_rand(&random);
    const float base_hue = color_random(&random) * 360;
    // a theme's mood: how colourful (some realms muted, some saturated) and how bright overall
    const float chroma_scale = 0.55f + color_random(&random) * 1.05f;
    const float lightness_shift = (color_random(&random) - 0.5f) * 0.12f;
    entity made[6][3][2];
    float3 lchs[6][3][2];
    for (byte h = 0; h < 6; h++) {
        const byte side = color_random(&random) < 0.5f;   // a harmony's side of the wheel, its whole ramp's
        for (byte l = 0; l < 3; l++) {
        float vivid_chroma = 1;
        for (sbyte c = 1; c >= 0; c--) {   // vivid first: muted at most half its chroma (on screen, after the gamut)
        float3 lch = make_theme_lch(&random, base_hue, chroma_scale, lightness_shift, side, h, l, c);
        if (c == 1) {
            vivid_chroma = color_rgb_to_oklch(oklch_to_color_rgb(lch)).y;
        } else if (lch.y > vivid_chroma * 0.5f) {
            lch.y = vivid_chroma * 0.5f;
        }
        const entity e2 = spawn_theme_color(world, e, h, l, c, lch);
        made[h][l][c] = e2;
        lchs[h][l][c] = lch;
        }
        }
    }
    for (byte h = 0; h < 6; h++) for (byte l = 0; l < 3; l++) for (byte c = 0; c < 2; c++) {
        const entity e2 = made[h][l][c];
        if (l > 0) {
            zox_link(world, e2, ColorDarkerLink, made[h][l - 1][c]);
        }
        if (l < 2) {
            zox_link(world, e2, ColorLighterLink, made[h][l + 1][c]);
        }
        zox_link(world, e2, ColorChromaLink, made[h][l][1 - c]);
        zox_link(world, e2, ColorBaseLink, made[0][l][c]);
    }
    link_theme_matches(world, made, lchs);
    spawn_theme_rarity_colors(world, e, &random);
    return e;
}

#define color_theme_size 41   // 36 by harmony, lightness and chroma, 5 by rarity

// the owner's theme (owner a theme, or what has one as its child), else 0
static inline entity find_color_theme(ecs* world, entity owner) {
    if (!zox_valid(owner)) {
        return 0;
    }
    const entity theme = zox_has(owner, ColorTheme) ? owner : zox_get_child_by_id(world, owner, zox_id(ColorTheme));
    return zox_valid(theme) ? theme : 0;
}

// its rarity's colour (0 Common to 4 Legendary), else fallback
color rarity_color(ecs* world, entity owner, byte rarity, color fallback) {
    const entity theme = find_color_theme(world, owner);
    const entity e = theme ? zox_get_child_by_id(world, theme, rarity_tag(rarity)) : 0;
    return zox_valid(e) ? zox_getv(e, Color) : fallback;
}

// the theme's colour entity of a harmony, lightness and chroma (owner a theme, or what has one as its child), else 0:
//  its links lead on (ColorDarkerLink..)
entity find_color_entity(ecs* world, entity owner, entity harmony, entity lightness, entity chroma) {
    const entity theme = find_color_theme(world, owner);
    if (!theme) {
        return 0;
    }
    iter it = zox_children(world, theme);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has_id(e, harmony) && zox_has_id(e, lightness) && zox_has_id(e, chroma)) {
                zox_children_end(it);
                return e;
            }
        }
    }
    return 0;
}

// the theme's colour entity (rarities' aside) most like a colour: where a varied or mixed one's links are read, else 0
entity find_nearest_color_entity(ecs* world, entity owner, color value) {
    const entity theme = find_color_theme(world, owner);
    if (!theme) {
        return 0;
    }
    const float3 lch = color_rgb_to_oklch(color_to_color_rgb(value));
    entity nearest = 0;
    float least = 0;
    iter it = zox_children(world, theme);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!zox_has(e, ColorMuted) && !zox_has(e, ColorVivid)) {
                continue;
            }
            const float3 other = zox_getv(e, ColorLCH);
            const float across = 2 * sinf(hues_apart(lch.z, other.z) / 57.29577951f * 0.5f);
            const float d = (lch.x - other.x) * (lch.x - other.x) + (lch.y - other.y) * (lch.y - other.y) + lch.y * other.y * across * across;
            if (!nearest || d < least) {
                nearest = e;
                least = d;
            }
        }
    }
    return nearest;
}

// one of the colours a theme's colour goes with (ColorMatchLinks) by a seed, 0 none
//  - beside: one it goes beside too, not its hue (a triad's third beside its second), 0 none
//  - ranked by what each is, not by its place in the links: ids differ a run, a seed's pick doesn't
entity find_color_match(ecs* world, entity e, lint seed, entity beside) {
    entity best = 0;
    uint highest = 0;
    zox_each_link(world, e, ColorMatchLinks, match) {
        const float3 lch = zox_getv(match, ColorLCH);
        if (beside && hues_apart(lch.z, zox_getv(beside, ColorLCH).z) < 40) {
            continue;
        }
        const uint rank = seed_stream((uint) seed, (uint) (lch.x * 1000) * 1000 + (uint) lch.z);
        if (!best || rank > highest) {
            best = match;
            highest = rank;
        }
    }
    return best;
}

// its colour, else fallback
color find_color(ecs* world, entity owner, entity harmony, entity lightness, entity chroma, color fallback) {
    const entity e = find_color_entity(world, owner, harmony, lightness, chroma);
    return e ? zox_getv(e, Color) : fallback;
}

// the coolest (ColorTemperature) of the theme's colours of a lightness and chroma, any harmony: its bluest, else
//  fallback (ice, water, shadows: a cool pick whatever the base's hue)
color find_coolest_color(ecs* world, entity owner, entity lightness, entity chroma, color fallback) {
    const entity theme = find_color_theme(world, owner);
    if (!theme) {
        return fallback;
    }
    entity coolest = 0;
    iter it = zox_children(world, theme);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has_id(e, lightness) && zox_has_id(e, chroma) &&
                (!coolest || zox_getv(e, ColorTemperature) < zox_getv(coolest, ColorTemperature))) {
                coolest = e;
            }
        }
    }
    return coolest ? zox_getv(coolest, Color) : fallback;
}

// the owner's theme colour with the same colour tags as tagged (a harmony, a lightness, a chroma: a ui style's pick)
color find_color_like(ecs* world, entity owner, entity tagged, color fallback) {
    entity harmony = 0, lightness = 0, chroma = 0;
    for (byte i = 0; i < 6; i++) {
        if (zox_has_id(tagged, color_harmony_tag(world, i))) {
            harmony = color_harmony_tag(world, i);
        }
    }
    for (byte i = 0; i < 3; i++) {
        if (zox_has_id(tagged, color_lightness_tag(world, i))) {
            lightness = color_lightness_tag(world, i);
        }
    }
    for (byte i = 0; i < 2; i++) {
        if (zox_has_id(tagged, color_chroma_tag(world, i))) {
            chroma = color_chroma_tag(world, i);
        }
    }
    return harmony && lightness && chroma ? find_color(world, owner, harmony, lightness, chroma, fallback) : fallback;
}

// as hues_apart, two colours'
static inline float hue_apart(const color a, const color b) {
    return hues_apart(color_rgb_to_oklch(color_to_color_rgb(a)).z, color_rgb_to_oklch(color_to_color_rgb(b)).z);
}

// a colour varied a little (a biome's or a kind's of its theme's): lightness, chroma and hue nudged by amount (0 to 1)
static inline color vary_color(const color value, lint seed, float amount) {
    uint random = (uint) seed ^ 0x68e31da4u;
    noise_rand(&random);
    float3 lch = color_rgb_to_oklch(color_to_color_rgb(value));
    lch.x += (color_random(&random) - 0.5f) * 0.16f * amount;
    lch.y *= 1 + (color_random(&random) - 0.5f) * 0.5f * amount;
    lch.z = hue_wrap(lch.z + (color_random(&random) - 0.5f) * 40 * amount);
    color varied = color_rgb_to_color(oklch_to_color_rgb(lch));
    varied.a = value.a;
    return varied;
}

// one of a theme's harmonies by a seed, neutral aside
//  - away: one it doesn't take (a grass's not its soil's), 0 none
static inline entity seeded_harmony(ecs* world, lint seed, entity away) {
    uint state = seed_stream((uint) seed, 31);
    entity harmony = away;
    while (harmony == away) {
        harmony = color_harmony_tag(world, seed_next_range(&state, 0, 5));
    }
    return harmony;
}

// a theme's colour of a lightness and chroma, its harmony by a seed (many of a kind: each its own hue, all of one theme),
//  varied by it too
static inline color find_seeded_color(ecs* world, entity owner, entity lightness, entity chroma, lint seed, entity away,
    float vary, color fallback)
{
    return vary_color(find_color(world, owner, seeded_harmony(world, seed, away), lightness, chroma, fallback), seed, vary);
}
