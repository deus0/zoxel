// tst: texture_mask, a frame drawn as a mask (TextureMask) and coloured as ui.frag does equals it drawn in its colours
//  - two frames by the frame graph, one a mask: its pixels clear, or red (fill) or green (outline) only, shaded
//  - the mask coloured by the fill and outline (view.glsl zox_ui_mask, here on the cpu) is the other's pixels, within 3
//  - run: bash bsh/tst.sh texture_mask
static entity zox_tst_tmask_textures[2];
static int zox_tst_tmask_frames;
static const color zox_tst_tmask_fill = { 90, 60, 120, 200 };
static const color zox_tst_tmask_outline = { 160, 140, 40, 255 };

static entity zox_tst_tmask_spawn(ecs* world, byte mask) {
    const entity e = spawn_texture(world, prefab_texture, (int2) { 24, 16 });
    zox_setv(e, FillColor, zox_tst_tmask_fill);
    zox_setv(e, OutlineColor, zox_tst_tmask_outline);
    zox_setv(e, OutlineThickness, 1);
    zox_setv(e, FrameCorner, 2);
    if (mask) {
        zox_add(e, TextureMask);
    }
    set_texture_graph(world, e, texture_graph_frame);
    return e;
}

byte zox_tst_texture_mask_ready(ecs* world) {
    if (!zox_tst_tmask_frames++) {
        for (int i = 0; i < 2; i++) {
            zox_tst_tmask_textures[i] = zox_tst_tmask_spawn(world, i);
        }
        return 0;
    }
    zox_tst_waiting = "the frames drawn";
    for (int i = 0; i < 2; i++) {
        const entity e = zox_tst_tmask_textures[i];
        if (!zox_has(e, TextureDirty) || texture_generating(world, e)) {
            return zox_tst_tmask_frames > 120;
        }
    }
    return 1;
}

// a mask's pixel coloured, straight alpha (as zox_ui_mask, before its premultiply)
static color zox_tst_tmask_color(color m, color fill, color outline) {
    const float base = texture_mask_base, sum = fmaxf(m.r + m.g, 1);
    const float fill_part = m.r / sum;
    return (color) {
        (byte) fminf(255, (fill.r * m.r + outline.r * m.g) / base + 0.5f),
        (byte) fminf(255, (fill.g * m.r + outline.g * m.g) / base + 0.5f),
        (byte) fminf(255, (fill.b * m.r + outline.b * m.g) / base + 0.5f),
        (byte) (m.a / 255.0f * (outline.a + (fill.a - outline.a) * fill_part) + 0.5f) };
}

void zox_tst_texture_mask_check(ecs* world) {
    const TextureData* drawn = zox_get(zox_tst_tmask_textures[0], TextureData);
    const TextureData* mask = zox_get(zox_tst_tmask_textures[1], TextureData);
    zox_tst_check(drawn->length == 24 * 16 && mask->length == drawn->length, "frames not drawn: [%i] [%i] pixels",
        drawn->length, mask->length);
    if (drawn->length != 24 * 16 || mask->length != drawn->length) {
        return;
    }
    int mixed = 0, wrong = 0, fills = 0, outlines = 0;
    for (int i = 0; i < mask->length; i++) {
        const color m = mask->value[i];
        mixed += m.b || (m.r && m.g) || (m.a && !m.r && !m.g);
        fills += m.r > 0;
        outlines += m.g > 0;
        const color c = m.a ? zox_tst_tmask_color(m, zox_tst_tmask_fill, zox_tst_tmask_outline) : color_clear;
        const color d = drawn->value[i];
        wrong += abs(c.r - d.r) > 3 || abs(c.g - d.g) > 3 || abs(c.b - d.b) > 3 || abs(c.a - d.a) > 3;
    }
    zox_tst_check(!mixed && fills && outlines, "mask channels: [%i] mixed, [%i] fill, [%i] outline", mixed, fills, outlines);
    zox_tst_check(!wrong, "[%i] of [%i] mask pixels coloured aren't the frame's", wrong, mask->length);
}
