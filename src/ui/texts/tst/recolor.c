// tst: text_recolor, a text's glyphs are masks (one glyph graph, TextureMask): a new colour draws nothing
//  - "Zox" drawn by the glyph graph: each glyph a mask, its pixels only clear, fill (red) or outline (green)
//  - its fill set (set_entity_text_fill, as a select or theme does): each glyph's FillColor the new one, none of them
//    drawn again or uploaded (Generate, Generating, TextureDirty) over the next frames
static entity zox_tst_trc_text;
static int zox_tst_trc_step, zox_tst_trc_frames, zox_tst_trc_redraws, zox_tst_trc_wrong, zox_tst_trc_glyphs;
static const color zox_tst_trc_color = { 200, 40, 40, 255 };

static void zox_tst_text_recolor_setup(void) {
    zox_tst_trc_text = 0;
    zox_tst_trc_step = zox_tst_trc_frames = zox_tst_trc_redraws = zox_tst_trc_wrong = zox_tst_trc_glyphs = 0;
}

// counts its glyphs still drawing, and (check) those not masks or not its new colour
static int zox_tst_trc_walk(ecs* world, byte check) {
    int busy = 0;
    iter it = zox_children(world, zox_tst_trc_text);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!zox_has(e, Glyph)) {
                continue;
            }
            busy += texture_generating(world, e) || zox_has(e, TextureDirty) || !zox_get(e, TextureData)->length;
            if (check) {
                zox_tst_trc_glyphs++;
                const TextureData* data = zox_get(e, TextureData);
                for (int j = 0; j < data->length; j++) {
                    const color c = data->value[j];
                    zox_tst_trc_wrong += c.b || (c.r && c.g) || (c.a && !c.r && !c.g);
                }
                zox_tst_trc_wrong += !zox_has(e, TextureMask) || !color_equals(zox_getv(e, FillColor), zox_tst_trc_color);
            }
        }
    }
    return busy;
}

static byte zox_tst_text_recolor_ready(ecs* world) {
    zox_tst_progress(zox_tst_trc_step);
    if (!zox_tst_trc_text) {
        zox_tst_waiting = "a player with a canvas";
        const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
        if (zox_valid(canvas)) {
            zox_tst_trc_text = spawn_text(world, prefab_text, canvas, int2_zero, float2_half, 24, zox_alignment_centre,
                (byte2) { 4, 4 }, "Zox", color_white, color_black);
        }
        return 0;
    }
    if (zox_tst_trc_step == 0) {
        zox_tst_waiting = "its glyphs drawn";
        if (++zox_tst_trc_frames < 5 || zox_tst_trc_walk(world, 0)) {
            return 0;
        }
        set_entity_text_fill(world, zox_tst_trc_text, zox_tst_trc_color);
        zox_tst_trc_frames = 0;
        zox_tst_trc_step = 1;
        return 0;
    }
    zox_tst_trc_redraws += zox_tst_trc_walk(world, 0);
    if (++zox_tst_trc_frames < 20) {
        return 0;
    }
    zox_tst_trc_walk(world, 1);
    return 1;
}

static void zox_tst_text_recolor_check(ecs* world) {
    zox_tst_check(zox_tst_trc_glyphs == 3, "[%i] glyphs for Zox", zox_tst_trc_glyphs);
    zox_tst_check(!zox_tst_trc_redraws, "recolouring drew glyphs again, [%i] glyph frames", zox_tst_trc_redraws);
    zox_tst_check(!zox_tst_trc_wrong, "[%i] glyph pixels or colours wrong (masks: red fill, green outline)", zox_tst_trc_wrong);
}
