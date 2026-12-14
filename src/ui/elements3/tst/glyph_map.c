// tst: ui3_glyph_map, a glyph mapped label (prefab_text3_mapped, texts' TextGlyphMap) beside a plain one (prefab_text3)
//  - the mapped text: a quad a shown letter, each quad's uvs in its letter's cell of its glyph map, its map linked, no
//    glyph entities: its label three entities
//  - the plain text: a glyph entity a shown letter, as before
//  - the map's cell of a letter equals the plain text's glyph texture of it, pixel for pixel (one glyph_draw)
// tst: ui3_glyph_map_pixels, the two drawn at the same place, captured: their letters' pixels the same shapes, on
//  their frame with no backdrop (3D texts have none: a box of their outline colour behind each, play test)
#define zox_tst_gm_text "Zox lvl 9"
static entity zox_tst_gm_plain, zox_tst_gm_mapped;

static entity2 zox_tst_gm_spawn(ecs* world, entity prefab, float scale) {
    return spawn_label3(world, zox_tst_gm_text, 16, (color) { 0, 0, 80, 255 }, (color) { 0, 0, 80, 255 },
        (color) { 0, 255, 0, 255 }, (color) { 0, 255, 0, 255 }, scale, 0, 0, prefab);
}

// shown letters of a text (not spaces)
static int zox_tst_gm_letters(ecs* world, entity text) {
    const TextData* data = zox_get(text, TextData);
    return calculate_total_zigels(data->value, data->length);
}

// a plain text's glyphs all drawn
static byte zox_tst_gm_glyphs_drawn(ecs* world, entity text) {
    entity glyphs[32];
    const int count = zox_get_children_by_id(world, text, glyphs, 32, zox_id(Glyph));
    for (int i = 0; i < count; i++) {
        if (texture_generating(world, glyphs[i]) || !zox_get(glyphs[i], TextureData)->length) {
            return 0;
        }
    }
    return count == zox_tst_gm_letters(world, text);
}

// a mapped text's mesh built and its map drawn
static byte zox_tst_gm_mapped_built(ecs* world, entity text) {
    const entity map = zox_get_link(world, text, MeshTextureLink);
    return zox_valid(map) && !zox_has(map, GenerateGlyphMap) && zox_get(map, TextureData)->length &&
        zox_get(text, MeshVertices)->length;
}

static int zox_tst_gm_tree(ecs* world, entity e) {
    int count = 1;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += zox_tst_gm_tree(world, it.entities[i]);
        }
    }
    return count;
}

static byte zox_tst_glyph_map_ready(ecs* world) {
    if (!zox_tst_gm_plain) {
        zox_tst_waiting = "the 3D prefabs";
        if (!zox_valid(prefab_canvas3) || !zox_valid(prefab_text3_mapped)) {
            return 0;
        }
        zox_tst_gm_plain = zox_tst_gm_spawn(world, prefab_text3, 1).y;
        zox_tst_gm_mapped = zox_tst_gm_spawn(world, prefab_text3_mapped, 1).y;
        return 0;
    }
    zox_tst_waiting = "the plain text's glyphs drawn, the mapped text's mesh and map";
    return zox_tst_gm_glyphs_drawn(world, zox_tst_gm_plain) && zox_tst_gm_mapped_built(world, zox_tst_gm_mapped);
}

static void zox_tst_glyph_map_check(ecs* world) {
    const entity text = zox_tst_gm_mapped;
    const int letters = zox_tst_gm_letters(world, text);
    const entity map = zox_get_link(world, text, MeshTextureLink);
    const MeshVertices* vertices = zox_get(text, MeshVertices);
    const MeshUVs* uvs = zox_get(text, MeshUVs);
    const MeshIndicies* indicies = zox_get(text, MeshIndicies);
    zox_tst_check(!zox_has(prefab_zigel, MaskBackdrop), "glyphs have a backdrop: always a transparent background");
    zox_tst_check(zox_has(map, GlyphMap), "the mapped text's texture isn't a glyph map");
    zox_tst_check(vertices->length == letters * 4 && uvs->length == letters * 4 && indicies->length == letters * 6,
        "[%i] letters made [%i] vertices [%i] uvs [%i] indices", letters, vertices->length, uvs->length, indicies->length);
    zox_tst_check(!zox_get_children_count(world, text), "the mapped text has [%i] children", zox_get_children_count(world, text));
    zox_tst_check(zox_tst_gm_tree(world, zox_get_parent(world, zox_get_parent(world, text))) == 3,
        "the mapped label isn't three entities");
    // each quad: its letter's cell
    const TextData* data = zox_get(text, TextData);
    int quad = 0, wrong = 0;
    for (uint j = 0; j < data->length && quad * 4 < uvs->length; j++) {
        const byte glyph = data->value[j];
        if (is_skip_zigel(glyph)) {
            continue;
        }
        float2 low = uvs->value[quad * 4], high = low;
        for (int k = 1; k < 4; k++) {
            const float2 uv = uvs->value[quad * 4 + k];
            low = (float2) { fminf(low.x, uv.x), fminf(low.y, uv.y) };
            high = (float2) { fmaxf(high.x, uv.x), fmaxf(high.y, uv.y) };
        }
        wrong += low.x < 0 || low.y < 0 || high.x > 1 || high.y > 1 ||
            (int) roundf(low.x * glyph_map_columns) != glyph % glyph_map_columns ||
            (int) roundf(low.y * glyph_map_rows) != glyph / glyph_map_columns ||
            fabsf((high.x - low.x) * glyph_map_columns - 1) > 0.001f || fabsf((high.y - low.y) * glyph_map_rows - 1) > 0.001f;
        quad++;
    }
    zox_tst_check(!wrong, "[%i] uvs outside the map or their letter's cell", wrong);
    // the plain text: its glyph entities, a letter each
    entity glyphs[32];
    const int count = zox_get_children_by_id(world, zox_tst_gm_plain, glyphs, 32, zox_id(Glyph));
    zox_tst_check(count == zox_tst_gm_letters(world, zox_tst_gm_plain), "the plain text has [%i] glyphs of [%i] letters",
        count, zox_tst_gm_letters(world, zox_tst_gm_plain));
    // a glyph's texture is its cell in the map
    const int2 map_size = zox_getv(map, TextureSize);
    const TextureData* map_data = zox_get(map, TextureData);
    int compared = 0, differ = 0;
    for (int i = 0; i < count; i++) {
        const byte glyph = zox_getv(glyphs[i], GlyphIndex);
        const int2 size = zox_getv(glyphs[i], TextureSize);
        const TextureData* pixels = zox_get(glyphs[i], TextureData);
        if (size.x != map_size.x / glyph_map_columns || pixels->length != size.x * size.y) {
            differ++;
            continue;
        }
        const int2 at = { (glyph % glyph_map_columns) * size.x, (glyph / glyph_map_columns) * size.y };
        for (int y = 0; y < size.y; y++) {
            for (int x = 0; x < size.x; x++) {
                differ += !color_equal(pixels->value[y * size.x + x], map_data->value[(at.y + y) * map_size.x + at.x + x]);
            }
        }
        compared++;
    }
    zox_log("[tst] ui3_glyph_map: [%i] letters, map [%ix%i], [%i] glyphs compared, [%i] pixels differ", letters,
        map_size.x, map_size.y, compared, differ);
    zox_tst_check(compared == count && !differ, "[%i] pixels of the map's cells differ from the glyphs'", differ);
    zox_delete(zox_get_parent(world, zox_get_parent(world, zox_tst_gm_plain)));
    zox_delete(zox_get_parent(world, zox_get_parent(world, zox_tst_gm_mapped)));
}

// ui3_glyph_map_pixels: the plain label drawn and captured, deleted, the mapped one at its place
static entity zox_tst_gmp_camera, zox_tst_gmp_label;
static uint zox_tst_gmp_passes;
static byte zox_tst_gmp_stage;
static int zox_tst_gmp_same = -1, zox_tst_gmp_differ = -1;
static int zox_tst_gmp_backdrop[2] = { -1, -1 };    // backdrop pixels: the font's green at half over the frame's blue

static void zox_tst_gmp_setup(void) {
    noskybox = 1;
    zox_disable_post_processing = 1;
#if defined(zox_module_universe) && defined(zox_sdl)
    zox_tst_ui_screen_setup();
#endif
}

// a label's elements on the gpu: its frame, its glyphs or its mesh and map
static byte zox_tst_gmp_uploaded(ecs* world, entity text) {
    entity elements[32];
    int count = zox_get_children_by_id(world, text, elements, 31, zox_id(Glyph));
    elements[count++] = zox_get_parent(world, text);
    if (zox_has(text, TextGlyphMap)) {
        const entity map = zox_get_link(world, text, MeshTextureLink);
        if (!zox_valid(map) || !zox_getv(map, TextureGPULink) || zox_has(map, TextureDirty) || zox_has(map, GenerateGlyphMap)) {
            return 0;
        }
        elements[count++] = text;
    } else if (!zox_tst_gm_glyphs_drawn(world, text)) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        const entity e = elements[i];
        if (zox_has(e, Initialize) || zox_has(e, PreInitialize) || zox_has(e, MeshDirty) || !zox_getv(e, MeshRenderCount) ||
            (zox_has(e, TextureGPULink) && (!zox_getv(e, TextureGPULink) || zox_has(e, TextureDirty)))) {
            return 0;
        }
    }
    return zox_tst_camera_render_passes >= zox_tst_gmp_passes + 4;
}

// letter pixels: the font's green over the frame's dark blue; backdrop: those mixed, green and blue
static byte* zox_tst_gmp_letters(const char* name, int2* size, int* backdrop) {
    byte* pixels = zox_load_bmp(zox_tst_path(name), size);
    if (!pixels) {
        return NULL;
    }
    *backdrop = 0;
    for (int i = 0; i < size->x * size->y; i++) {
        const byte* p = pixels + i * 3;
        *backdrop += p[1] > 60 && p[1] < 180 && p[2] > 20 && p[0] < 20;
        pixels[i] = p[1] > 120 && p[1] > p[0] + 60 && p[1] > p[2] + 60;
    }
    return pixels;
}

static byte zox_tst_glyph_map_pixels_ready(ecs* world) {
    zox_tst_progress(zox_tst_gmp_stage);
    fog_density = 0;
    if (zox_tst_gmp_stage == 0) {
        if (!zox_valid(main_app) || !zox_valid(prefab_text3_mapped)) {
            return 0;
        }
        apply_post_processing_setting(world, main_app, 0);
        const float3 eye = { 0, 0, 2 };
        zox_tst_gmp_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, float3_zero), 60,
            viewport_grid_cell(0, 1, 1));
        zox_setv(zox_tst_gmp_camera, Color, ((color) { 20, 24, 32, 255 }));
        zox_tst_gmp_label = zox_tst_gm_spawn(world, prefab_text3, 0.5f).y;
        nohud = 1;
        zox_tst_gmp_passes = zox_tst_camera_render_passes;
        zox_tst_gmp_stage = 1;
        return 0;
    }
    if (zox_tst_gmp_stage == 1 || zox_tst_gmp_stage == 3) {
        zox_tst_waiting = zox_tst_gmp_stage == 1 ? "the plain label drawn" : "the mapped label drawn";
        if (!zox_tst_gmp_uploaded(world, zox_tst_gmp_label) || !zox_tst_ui_drawn(world)) {
            return 0;
        }
        zox_tst_ui_capture(zox_tst_gmp_stage == 1 ? "ui3_glyph_map_plain.bmp" : "ui3_glyph_map_mapped.bmp");
        zox_tst_gmp_stage++;
        return 0;
    }
    if (zox_screenshot_request[0]) {
        return 0;
    }
    if (zox_tst_gmp_stage == 2) {
        zox_delete(zox_get_parent(world, zox_get_parent(world, zox_tst_gmp_label)));
        zox_tst_gmp_label = zox_tst_gm_spawn(world, prefab_text3_mapped, 0.5f).y;
        zox_tst_gmp_passes = zox_tst_camera_render_passes;
        zox_tst_gmp_stage = 3;
        return 0;
    }
    int2 size_a = int2_zero, size_b = int2_zero;
    byte* a = zox_tst_gmp_letters("ui3_glyph_map_plain.bmp", &size_a, &zox_tst_gmp_backdrop[0]);
    byte* b = zox_tst_gmp_letters("ui3_glyph_map_mapped.bmp", &size_b, &zox_tst_gmp_backdrop[1]);
    if (a && b && int2_equals(size_a, size_b)) {
        zox_tst_gmp_same = zox_tst_gmp_differ = 0;
        for (int i = 0; i < size_a.x * size_a.y; i++) {
            zox_tst_gmp_same += a[i] && b[i];
            zox_tst_gmp_differ += a[i] != b[i];
        }
    }
    free(a);
    free(b);
    return 1;
}

static void zox_tst_glyph_map_pixels_check(ecs* world) {
    zox_log("[tst] ui3_glyph_map_pixels: letter pixels in both [%i], in one only [%i], backdrop [%i] [%i]", zox_tst_gmp_same,
        zox_tst_gmp_differ, zox_tst_gmp_backdrop[0], zox_tst_gmp_backdrop[1]);
    zox_tst_check(zox_tst_gmp_same > 200, "the letters weren't drawn: [%i] pixels", zox_tst_gmp_same);
    zox_tst_check(zox_tst_gmp_differ >= 0 && zox_tst_gmp_differ * 20 <= zox_tst_gmp_same,
        "the mapped letters' shapes differ: [%i] pixels in one only, [%i] in both", zox_tst_gmp_differ, zox_tst_gmp_same);
    zox_tst_check(zox_tst_gmp_backdrop[0] == 0 && zox_tst_gmp_backdrop[1] == 0,
        "3D letters drawn on a backdrop: [%i] plain, [%i] mapped pixels", zox_tst_gmp_backdrop[0], zox_tst_gmp_backdrop[1]);
    zox_delete(zox_get_parent(world, zox_get_parent(world, zox_tst_gmp_label)));
    zox_delete(zox_tst_gmp_camera);
}
