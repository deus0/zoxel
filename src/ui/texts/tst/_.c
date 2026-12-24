// tst: text_order, glyphs keep their order while a text animates (dialogue style typing)
//  - types a text one character at a time, then shrinks, swaps and regrows it
//  - after each step settles, every glyph must have a unique ChildIndex in [0, n), show the character at that index,
//    sit at that character's position, and have a finished font texture (dynamic labels occasionally lost theirs)
//  - repeated text creation, including large strings, is leak-checked in memory builds (spawn_text's temporary is freed)
//  - run: bash bsh/tst.sh text_order
#define zox_tst_text_settle_frames 4
const char* zox_tst_text_steps_final[] = {
    "Hi!",              // shrink
    "Yo?",              // same length, new characters
    "",                 // empty
    "Goodbye\nworld",   // regrow with a skipped new line
};
const char* zox_tst_text_typed = "Hello brave\nadventurer, zoxel!";
entity zox_tst_text = 0;
int zox_tst_text_step = 0;      // typed characters, then final steps
int zox_tst_text_frames = 0;    // frames since the last change
int zox_tst_text_verified = 0;  // steps checked
int zox_tst_text_failed_steps = 0;

static inline int zox_tst_text_steps_count() {
    return strlen(zox_tst_text_typed) + (int) (sizeof(zox_tst_text_steps_final) / sizeof(char*));
}

// text for a step: typed prefixes, then the final steps
static inline void zox_tst_text_for_step(int step, char* buffer, int size) {
    const int typed = strlen(zox_tst_text_typed);
    if (step < typed) {
        snprintf(buffer, size, "%.*s", step + 1, zox_tst_text_typed);
    } else {
        snprintf(buffer, size, "%s", zox_tst_text_steps_final[step - typed]);
    }
}

// a text's glyphs all drawn (their glyph graph's stack run: a few frames past a budget)
byte zox_tst_text_drawn(ecs* world, entity text) {
    byte drawn = 1;
    iter it = zox_children(world, text);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            drawn &= !zox_has(e, Glyph) || (!texture_generating(world, e) && zox_get(e, TextureData)->length);
        }
    }
    return drawn;
}

// checks the text's glyphs against its TextData, one check per step so a broken text doesn't spam
void zox_tst_text_verify(ecs* world, entity text, const char* label) {
    const TextData* data = zox_get(text, TextData);
    const byte font_size = zox_getv(text, TextFontSize);
    const byte alignment = zox_getv(text, TextAlignment);
    const byte2 padding = zox_getv(text, TextPadding);
    const uint expected = calculate_total_zigels(data->value, data->length);
    byte seen[256] = { 0 };
    uint count = 0;
    int errors = 0;
    char first_error[256] = { 0 };
    iter it2 = zox_children(world, text);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity e2 = it2.entities[j];
            if (!zox_valid(e2) || !zox_has(e2, Glyph)) {
                continue;
            }
            count++;
            const uint child_index = zox_getv(e2, ChildIndex);
            if (child_index >= expected || child_index >= 256) {
                if (!errors++) snprintf(first_error, sizeof(first_error), "glyph [%s] ChildIndex [%u] >= [%u]", zox_getn(e2), child_index, expected);
                continue;
            }
            if (seen[child_index]++) {
                if (!errors++) snprintf(first_error, sizeof(first_error), "ChildIndex [%u] used twice", child_index);
                continue;
            }
            const uint data_index = child_index_to_text_array_index(data->value, data->length, child_index);
            const byte character = data->value[data_index];
            const byte glyph = zox_getv(e2, GlyphIndex);
            if (glyph != character) {
                if (!errors++) snprintf(first_error, sizeof(first_error), "glyph [%u] shows [%c], expected [%c]",
                    child_index, convert_to_ascii(glyph), convert_to_ascii(character));
                continue;
            }
            if (!zox_get(e2, TextureData)->length || texture_generating(world, e2)) {
                if (!errors++) snprintf(first_error, sizeof(first_error), "glyph [%u] [%c] has no finished font texture",
                    child_index, convert_to_ascii(character));
                continue;
            }
            const int2 position = calculate_position(data->value, data->length, data_index, font_size, alignment, padding, default_line_padding);
            const int2 actual = zox_getv(e2, LayoutPosition);
            if (!int2_equals(actual, position)) {
                if (!errors++) snprintf(first_error, sizeof(first_error), "glyph [%u] [%c] at [%ix%i], expected [%ix%i]",
                    child_index, convert_to_ascii(character), actual.x, actual.y, position.x, position.y);
            }
        }
    }
    if (count != expected && !errors) {
        snprintf(first_error, sizeof(first_error), "[%u] glyphs for [%u] characters", count, expected);
    }
    if (count != expected) {
        errors++;
    }
    zox_tst_check(!errors, "[%s] [%i] glyph errors, first: %s", label, errors, first_error);
    zox_tst_text_verified++;
    if (errors) {
        zox_tst_text_failed_steps++;
    }
}

byte zox_tst_text_order_ready(ecs* world) {
    if (!zox_valid(zox_tst_text)) {
        zox_tst_waiting = "a player with a canvas";
        entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
        if (!zox_valid(canvas)) {
            return 0;
        }
        zox_tst_text = spawn_text(world, prefab_text, canvas,
            int2_zero, float2_half, 24, zox_alignment_centre, (byte2) { 4, 4 },
            "", color_white, color_black);
        zox_tst_text_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the text animation steps to finish";
    zox_tst_text_frames++;
    // settled, its glyphs drawn (a frame or two after they're made)
    if (zox_tst_text_frames < zox_tst_text_settle_frames ||
        (!zox_tst_text_drawn(world, zox_tst_text) && zox_tst_text_frames < 60)) {
        return 0;
    }
    char text[128];
    if (zox_tst_text_step > 0) {
        // verify the previous step once it settled
        zox_tst_text_for_step(zox_tst_text_step - 1, text, sizeof(text));
        zox_tst_text_verify(world, zox_tst_text, text);
        // fail fast, one broken step tells us enough
        if (zox_tst_text_failed_steps >= 3) {
            return 1;
        }
    }
    if (zox_tst_text_step >= zox_tst_text_steps_count()) {
        return 1;
    }
    zox_tst_text_for_step(zox_tst_text_step, text, sizeof(text));
    set_entity_text(world, zox_tst_text, text);
    zox_tst_text_step++;
    zox_tst_text_frames = 0;
    return 0;
}

void zox_tst_text_order_check(ecs* world) {
    zox_log("[tst] text steps verified [%i], failed [%i]", zox_tst_text_verified, zox_tst_text_failed_steps);
    zox_tst_check(zox_tst_text_verified > 0, "no text steps were verified");
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    for (int i = 0; i < 10; i++) {
        const entity text = spawn_text(world, prefab_text, canvas, int2_zero, float2_half, 24, zox_alignment_centre,
            byte2_zero, "A label whose converted text is copied into its entity", color_white, color_black);
        const TextData* data = zox_get(text, TextData);
        zox_tst_check(data && is_zext(data, "A label whose converted text is copied into its entity"),
            "spawned text lost its converted data [%i]", i);
        zox_delete(text);
    }
    char large[8193];
    memset(large, 'x', 8192);
    large[8192] = 0;
    for (int i = 0; i < 32; i++) {
        zox_delete(spawn_text(world, prefab_text, canvas, int2_zero, float2_half, 24, zox_alignment_centre,
            byte2_zero, large, color_white, color_black));
    }
}

// tst: text_data, the zext helpers labels and dialogue use (pure, no entities)
//  - ASCII round trips and conversion ownership are in collections/strings (tst strings)
//  - set_zext / is_zext, empty and NULL text
//  - set_zext_cut / is_zext_cut at every length of a 300 character line (dialogue typing, TargetText is 512)
//  - glyph counts and child index -> text index skip spaces and new lines, and agree with each other
//  - line sizes: widest line, line count (a trailing new line isn't a line)
byte zox_tst_text_data_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_text_data_check(ecs* world) {
    (void) world;
    // ASCII conversion and round trips are owned by collections/strings (tst strings)
    // set / is
    TextData text = { 0 };
    set_zext(&text, "Hello zoxel");
    zox_tst_check(text.length == 11 && is_zext(&text, "Hello zoxel") && !is_zext(&text, "Hello zoxe!") && !is_zext(&text, "Hello"),
        "set_zext / is_zext disagree");
    set_zext(&text, "");
    zox_tst_check(text.length == 0 && is_zext(&text, "") && is_zext(&text, NULL), "empty text isn't empty");
    set_zext(&text, NULL);
    zox_tst_check(text.length == 0, "NULL text has length [%i]", text.length);
    // typing a long dialogue line one character at a time
    char line[301];
    for (int i = 0; i < 300; i++) {
        line[i] = "the quick brown fox, jumps over the lazy dog!\n"[i % 46];
    }
    line[300] = 0;
    int cut_errors = 0;
    int first_bad = -1;
    for (uint n = 0; n <= 300; n++) {
        set_zext_cut(&text, line, n);
        byte ok = text.length == n && is_zext_cut(&text, line, n);
        for (uint i = 0; ok && i < n; i++) {
            ok = text.value[i] == convert_ascii(line[i]);
        }
        if (!ok) {
            cut_errors++;
            if (first_bad == -1) {
                first_bad = n;
            }
        }
    }
    zox_tst_check(!cut_errors, "typing a 300 character line: [%i] lengths wrong, first at [%i] (length [%i])", cut_errors, first_bad, text.length);
    // glyphs and indexes
    set_zext(&text, "ab c\nde  f\n");
    const uint glyphs = calculate_total_zigels(text.value, text.length);
    zox_tst_check(glyphs == 6, "[%u] glyphs in \"ab c|de  f|\", expected 6", glyphs);
    int index_errors = 0;
    for (uint c = 0; c < glyphs; c++) {
        const uint index = child_index_to_text_array_index(text.value, text.length, c);
        index_errors += index >= (uint) text.length ||
            is_skip_zigel(text.value[index]) ||
            calculate_zigel_index(text.value, text.length, c) != text.value[index];
    }
    zox_tst_check(!index_errors, "[%i] child index -> text index errors", index_errors);
    zox_tst_check(get_zext_max_x(text.value, text.length) == 5, "widest line is [%i], expected 5", get_zext_max_x(text.value, text.length));
    zox_tst_check(get_zext_max_y(text.value, text.length) == 2, "line count is [%i], expected 2", get_zext_max_y(text.value, text.length));
    zox_tst_check(get_zext_x(text.value, 6) == 1 && get_zext_y(text.value, text.length, 6) == 1, "position of [e] is [%ix%i], expected [1x1]",
        get_zext_x(text.value, 6), get_zext_y(text.value, text.length, 6));
    // wrapping: spaces become new lines where a word would pass the width, long words overflow, new lines kept
    char wrap[64];
    snprintf(wrap, sizeof(wrap), "the quick brown fox jumps");
    text_wrap(wrap, 10);
    zox_tst_check(!strcmp(wrap, "the quick\nbrown fox\njumps"), "wrapped to 10 is [%s]", wrap);
    snprintf(wrap, sizeof(wrap), "a extraordinarily long\nword ok");
    text_wrap(wrap, 6);
    zox_tst_check(!strcmp(wrap, "a\nextraordinarily\nlong\nword\nok"), "a long word wrapped to 6 is [%s]", wrap);
    snprintf(wrap, sizeof(wrap), "fits");
    text_wrap(wrap, 4);
    zox_tst_check(!strcmp(wrap, "fits"), "a line as wide as its width wrapped [%s]", wrap);
    // truncating: past its rows, the last line that fits ends in ...
    snprintf(wrap, sizeof(wrap), "one line\ntwo line\nthree");
    text_truncate(wrap, 2);
    zox_tst_check(!strcmp(wrap, "one line\ntwo l..."), "truncated to 2 rows is [%s]", wrap);
    snprintf(wrap, sizeof(wrap), "ab\ncd\nef");
    text_truncate(wrap, 1);
    zox_tst_check(!strcmp(wrap, "ab..."), "a short line truncated is [%s]", wrap);
    snprintf(wrap, sizeof(wrap), "one\ntwo\n");
    text_truncate(wrap, 2);
    zox_tst_check(!strcmp(wrap, "one\ntwo\n"), "a text that fits truncated to [%s]", wrap);
    resize_TextData(&text, 0);
}


// tst: ui_scale, a ui's LocalScale1 scales it and its children (transforms2/sys/children.c), and pops (ui/fun/pop.c)
//  - a text at half scale: its glyphs' Scale1 and matrices are half, their offsets from it half their LocalPosition2
//  - ui_pop_in grows it from nothing back to 1, ui_pop_out shrinks it and deletes it
entity zox_tst_scale_text = 0;
int zox_tst_scale_stage = 0;
int zox_tst_scale_frames = 0;
int zox_tst_scale_glyphs = 0;       // glyphs checked at half scale
int zox_tst_scale_wrong = 0;        // of them, wrong scale, matrix or position
float zox_tst_scale_popped = 0;     // its LocalScale1 after popping in
double zox_tst_scale_started = 0;   // its pop's start: the pops are tweens in time (0.22s in, 0.16s out), capped at 2s

byte zox_tst_ui_scale_ready(ecs* world) {
    zox_tst_scale_frames++;
    zox_tst_progress(zox_tst_scale_stage);
    if (zox_tst_scale_stage == 0) {
        zox_tst_waiting = "a player with a canvas";
        const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
        if (!zox_valid(canvas)) {
            return 0;
        }
        zox_tst_scale_text = spawn_text(world, prefab_text, canvas, int2_zero, float2_half, 24, zox_alignment_centre,
            (byte2) { 4, 4 }, "scale me", color_white, color_black);
        zox_setv(zox_tst_scale_text, LocalScale1, 0.5f);
        zox_tst_scale_stage = 1;
        zox_tst_scale_frames = 0;
        return 0;
    }
    if (zox_tst_scale_stage == 1) {
        zox_tst_waiting = "its glyphs at half scale";
        zox_tst_scale_glyphs = 0;
        zox_tst_scale_wrong = 0;
        const float2 origin = zox_getv(zox_tst_scale_text, Position2);
        iter it = zox_children(world, zox_tst_scale_text);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                const entity glyph = it.entities[i];
                if (!zox_has(glyph, Glyph)) {
                    continue;
                }
                zox_tst_scale_glyphs++;
                const float4x4 matrix = zox_getv(glyph, TransformMatrix);
                const float2 offset = float2_sub(zox_getv(glyph, Position2), origin);
                const float2 expected = float2_multiply_float(zox_getv(glyph, LocalPosition2), 0.5f);
                zox_tst_scale_wrong += fabsf(zox_getv(glyph, Scale1) - 0.5f) > 0.001f || fabsf(matrix.x.x - 0.5f) > 0.001f ||
                    float2_distance(offset, expected) > 0.0001f;
            }
        }
        // all 7 glyphs at half scale, or a 60 frame cap for the checks to say which weren't
        if ((zox_tst_scale_glyphs != 7 || zox_tst_scale_wrong) && zox_tst_scale_frames < 60) {
            return 0;
        }
        ui_pop_in(world, zox_tst_scale_text);
        zox_tst_scale_started = zox_current_time;
        zox_tst_scale_stage = 2;
        zox_tst_scale_frames = 0;
        return 0;
    }
    if (zox_tst_scale_stage == 2) {
        zox_tst_waiting = "it to pop in";
        // its pop ended at 1 (held there two frames: ease out back overshoots past 1 on the way), or a 2s cap
        //  for the check to say where it stopped (a frame cap ran out first at a module build's frame rate)
        static float last = -1;
        last = zox_tst_scale_popped;
        zox_tst_scale_popped = zox_getv(zox_tst_scale_text, LocalScale1);
        const byte held = fabsf(zox_tst_scale_popped - 1) < 0.001f && fabsf(last - 1) < 0.001f;
        if (!held && zox_current_time - zox_tst_scale_started < 2) {
            return 0;
        }
        ui_pop_out(world, zox_tst_scale_text);
        zox_tst_scale_started = zox_current_time;
        zox_tst_scale_stage = 3;
        zox_tst_scale_frames = 0;
        return 0;
    }
    zox_tst_waiting = "it to pop out and be deleted";
    return !zox_valid(zox_tst_scale_text) || zox_current_time - zox_tst_scale_started >= 2;
}

void zox_tst_ui_scale_check(ecs* world) {
    zox_tst_check(zox_tst_scale_glyphs == 7, "[%i] glyphs checked, \"scale me\" has 7", zox_tst_scale_glyphs);
    zox_tst_check(!zox_tst_scale_wrong, "[%i] glyphs didn't follow their text's half scale (scale, matrix or offset)", zox_tst_scale_wrong);
    zox_tst_check(fabsf(zox_tst_scale_popped - 1) < 0.001f, "popped in to [%.3f], not 1", zox_tst_scale_popped);
    zox_tst_check(!zox_valid(zox_tst_scale_text), "it wasn't deleted after popping out");
}

// tst: text_fit_grow, a fitted text grown past its width the frame its glyphs update (an input field's '_' added):
//  its font shrinks (text_fit_system deletes its glyphs) as glyph_spawn_system grows it; every glyph's back after
//  (a seed's first digit was lost: the deleted glyphs still counted, only the new last one spawned)
//  - run: bash bsh/tst.sh text_fit_grow
entity zox_tst_fit_text = 0;
int zox_tst_fit_frames = 0;

byte zox_tst_text_fit_grow_ready(ecs* world) {
    if (!zox_valid(zox_tst_fit_text)) {
        zox_tst_waiting = "a player with a canvas";
        const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
        if (!zox_valid(canvas)) {
            return 0;
        }
        zox_tst_fit_text = spawn_text(world, prefab_text, canvas, int2_zero, float2_half, 24, zox_alignment_centre,
            (byte2) { 4, 4 }, "0123456789", color_white, color_black);
        zox_add(zox_tst_fit_text, TextFit);
        zox_setv(zox_tst_fit_text, TextFitFontSize, 24);
        zox_setv(zox_tst_fit_text, TextFitWidth, 10 * 24 + 8);
        return 0;
    }
    zox_tst_waiting = "the grown text to settle";
    if (++zox_tst_fit_frames == 4) {
        set_zext(zox_getm(zox_tst_fit_text, TextData), "0123456789_");
        zox_add(zox_tst_fit_text, Update);
    }
    return zox_tst_fit_frames >= 10;
}

void zox_tst_text_fit_grow_check(ecs* world) {
    zox_tst_check(zox_getv(zox_tst_fit_text, TextFontSize) < 24, "the grown text's font didn't shrink to fit");
    zox_tst_text_verify(world, zox_tst_fit_text, "0123456789_");
}

#include "recolor.c"

void zox_tsts_texts() {
    zox_tst_add("text_recolor", zox_tst_text_recolor_ready, zox_tst_text_recolor_check, 30);
    zox_tst_set_setup("text_recolor", zox_tst_ui_setup_or(zox_tst_text_recolor_setup), 1);
    zox_tst_set_args("text_recolor", "--window 128x128");
    zox_tst_set_app("text_recolor");
    zox_tst_add("text_data", zox_tst_text_data_ready, zox_tst_text_data_check, 30);
    zox_tst_add("text_order", zox_tst_text_order_ready, zox_tst_text_order_check, 60);
    zox_tst_set_setup("text_order", zox_tst_ui_setup_or(NULL), 1);
    zox_tst_add("text_fit_grow", zox_tst_text_fit_grow_ready, zox_tst_text_fit_grow_check, 30);
    zox_tst_set_setup("text_fit_grow", zox_tst_ui_setup_or(NULL), 1);
    zox_tst_set_args("text_fit_grow", "--window 128x128");
    zox_tst_set_app("text_fit_grow");
    zox_tst_add("ui_scale", zox_tst_ui_scale_ready, zox_tst_ui_scale_check, 60);
    zox_tst_set_setup("ui_scale", zox_tst_ui_setup_or(NULL), 1);
}
