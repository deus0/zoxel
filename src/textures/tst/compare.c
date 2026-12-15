// tst: texture_graphs, every texture graph's drawing against the old generators' (refs: tst/ref, compare_cases.c)
//  - a texture per case, its graph run on Generate (a process each, all at once): frames, icons, arrows, pluses, water
//  - each the same size, colours, thickness, corners and seed as its ref; saved (after.bmp) beside a diff (diff.bmp:
//    white where they differ) in tst/textures/texture_graphs/<case>_*
//  - frames: their cut corners, outline, its lighter corners and fill (its gradient) as before, the bevel and rule
//    also following the cut corners now (a few pixels), each shade within 1 of before
//  - arrows, pluses and water the same; icons' circles even about their centre now (shapes2: from pixel centres),
//    their 48 pixel ring a pixel off in places (under 5%)
//  - the frame graph, run by its 5 textures at once, never written (zox_tst_graph_unchanged)
//  - run: bash bsh/tst.sh texture_graphs
static entity zox_tst_tex_textures[zox_tst_tex_cases];
static int zox_tst_tex_frames;
static char* zox_tst_tex_frame_before;
// the most of a case's pixels its graph's drawing may differ by from its ref: as kinds are drawn now
static const float zox_tst_tex_allowed[] = { 0.01f, 0.05f, 0, 0, 0 };

static entity zox_tst_tex_graph(byte kind) {
    const entity graphs[] = { texture_graph_frame, texture_graph_icon, texture_graph_arrow, texture_graph_plus,
        texture_graph_water };
    return graphs[kind];
}

byte zox_tst_texture_graphs_ready(ecs* world) {
    if (!zox_tst_tex_frames++) {
        zox_tst_tex_frame_before = zox_tst_graph_text(world, texture_graph_frame, "graph_before.txt");
        for (int i = 0; i < zox_tst_tex_cases; i++) {
            const ZoxTstTextureCase* c = &zox_tst_tex_cases_list[i];
            const entity e = zox_new();
            zox_add(e, Texture);
            zox_setv(e, TextureSize, c->size);
            zox_setv(e, TextureData, 0);
            zox_setv(e, TextureFrames, 0);
            zox_setv(e, FillColor, c->kind == zox_tst_tex_water ? zox_tst_tex_water_fill : zox_tst_tex_fill);
            zox_setv(e, OutlineColor, zox_tst_tex_outline);
            zox_setv(e, OutlineThickness, c->thickness);
            zox_setv(e, FrameCorner, c->corner);
            zox_setv(e, Seed, c->seed);
            set_texture_graph(world, e, zox_tst_tex_graph(c->kind));
            zox_tst_tex_textures[i] = e;
        }
        return 0;
    }
    zox_tst_waiting = "the textures' graphs to end";
    for (int i = 0; i < zox_tst_tex_cases; i++) {
        const entity e = zox_tst_tex_textures[i];
        if (!zox_has(e, TextureDirty) || zox_valid(zox_get_link(world, e, NodeProcessLink)) || zox_getv(e, Generate)) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_tex_save(const char* name, const char* suffix, const color* pixels, int2 size) {
    char file[128];
    snprintf(file, sizeof(file), "%s_%s.bmp", name, suffix);
    TextureData data = { (int) (size.x * size.y), (color*) pixels };
    save_texture_to_bmp(zox_tst_path(file), &data, size);
}

void zox_tst_texture_graphs_check(ecs* world) {
    zox_log("[tst] texture_graphs drawn in [%i] frames", zox_tst_tex_frames);
    for (int i = 0; i < zox_tst_tex_cases; i++) {
        const ZoxTstTextureCase* c = &zox_tst_tex_cases_list[i];
        const entity e = zox_tst_tex_textures[i];
        const int length = zox_tst_tex_length(c);
        const int2 image = zox_tst_tex_image_size(c);
        const color* after = c->kind == zox_tst_tex_water ? zox_get(e, TextureFrames)->value : zox_get(e, TextureData)->value;
        const int after_length = c->kind == zox_tst_tex_water ? zox_get(e, TextureFrames)->length : zox_get(e, TextureData)->length;
        TextureData before = { 0 };
        int2 before_size = int2_zero;
        char* path = zox_tst_tex_ref_path(c);
        const byte loaded = load_texture_from_bmp(path, &before, &before_size);
        free(path);
        const byte same_size = loaded && int2_equal(before_size, image) && after_length == length;
        zox_tst_check(same_size, "[%s] its ref or drawing is missing or another size", c->name);
        if (!same_size) {
            free(before.value);
            continue;
        }
        color* diff = calloc(length, sizeof(color));
        int different = 0, far_off = 0;
        for (int p = 0; p < length; p++) {
            const color a = before.value[p], b = after[p];
            const int most = int_max(int_max(abs_integer(a.r - b.r), abs_integer(a.g - b.g)),
                int_max(abs_integer(a.b - b.b), abs_integer(a.a - b.a)));
            different += most > 0;
            far_off += most > 1;
            diff[p] = most > 1 ? color_white : (most ? (color) { 128, 128, 128, 255 } : color_black);
        }
        zox_tst_tex_save(c->name, "after", after, image);
        zox_tst_tex_save(c->name, "before", before.value, image);
        zox_tst_tex_save(c->name, "diff", diff, image);
        free(diff);
        free(before.value);
        zox_log("[tst] [%s] [%i] of [%i] pixels differ, [%i] by more than 1", c->name, different, length, far_off);
        zox_tst_check(far_off <= zox_tst_tex_allowed[c->kind] * length, "[%s] [%i] of [%i] pixels differ from before",
            c->name, far_off, length);
    }
    zox_tst_graph_unchanged(world, texture_graph_frame, zox_tst_tex_frame_before);
    for (int i = 0; i < zox_tst_tex_cases; i++) {
        zox_delete(zox_tst_tex_textures[i]);
    }
}
