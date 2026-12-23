// The music editor's roll (ins/music.c), kept as its music is: read each frame, drawn again where it changed
//  - a bar's place at zoom 1 is its PanBase, from the roll's middle: x from the song's start, y from its rows' middle
//  - only the notes in view have bars, spawned and deleted as it scrolls
//  - followed as it plays: past its right edge, or off its left, the view turns to where it is
static const char* const music_note_names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

static inline byte music_note_black(int note) {
    return music_note_names[note % 12][1] == '#';
}

// a note's middle from the rows' middle, at zoom 1
static inline int music_editor_note_y(const music_editor_view* view, int note) {
    return (2 * note - view->low - view->high) * music_editor_row / 2;
}

// the note whose row a height from the roll's middle is in
static inline int music_editor_note_at(const music_editor_view* view, float y) {
    return (int) floorf(((y - view->scroll.y) / view->zoom / music_editor_row) + (view->low + view->high + 1) / 2.0f);
}


static void music_editor_place(ecs* world, entity e, int2 position, int2 size) {
    zox_setv(e, LayoutPosition, position);
    if (!int2_equals(zox_getv(e, LayoutSize), size)) {
        zox_setv(e, LayoutSize, size);
        zox_add(e, LayoutSizeDirty);
    }
}

static void music_editor_fill(ecs* world, entity e, color tint) {
    TextureData* pixels = zox_getm(e, TextureData);
    resize_TextureData(pixels, 1);
    pixels->value[0] = tint;
    zox_add(e, TextureDirty);
}

// another song: its rows, its keys' names, and its name and instruments in the header
static void music_editor_song(ecs* world, entity tab, entity music, music_editor_view* view, const ordered_children* notes) {
    view->low = view->count ? 127 : 48;
    view->high = view->count ? 0 : 72;
    byte used[instrument_end] = { 0 };
    for (int i = 0; i < notes->length; i++) {
        const int note = zox_getv(notes->value[i], SoundFrequencyIndex);
        view->low = int_min(view->low, note);
        view->high = int_max(view->high, note);
        const byte instrument = zox_getv(notes->value[i], InstrumentType);
        used[is_instrument(instrument) ? instrument : 0] = 1;   // an imported song's is a sound file's
    }
    view->low = int_max(0, view->low - 2);
    view->high += 2;
    memset(view->instruments, 0, sizeof(view->instruments));
    for (int i = 1, count = 0; i < instrument_end && count < music_editor_instruments; i++) {
        if (used[i]) {
            view->instruments[count++] = i;
        }
    }
    view->seconds = zox_has(music, Seed) ? zox_getv(music, MusicSpeed) * song_steps_per_bar : 4;
    const entity parents[] = { zox_get_child_by_id(world, tab, zox_id(MusicRollKeys)),
        zox_get_child_by_id(world, tab, zox_id(MusicTitles)) };
    for (int i = 0; i < 2; i++) {
        entity_array_d* old = zox_children_collect(world, parents[i], zox_id(TextData));
        for (size_t j = 0; j < old->size; j++) {
            zox_delete(old->data[j]);
        }
        dispose_entity_array_d(old);
    }
    char text[64];
    // the white keys' names, past the song's own rows too
    for (int note = int_min(view->low, 12); note <= int_max(view->high, 96); note++) {
        if (music_note_black(note)) {
            continue;
        }
        snprintf(text, sizeof(text), "%s%i", music_note_names[note % 12], note / 12);
        const entity label = spawn_text(world, prefab_text, parents[0], int2_zero, (float2) { 0, 0.5f }, 8,
            zox_alignment_left, byte2_zero, text, editor_window_fill, color_clear);
        zox_setv(label, Layer, zox_getv(parents[0], Layer) + 1);
        zox_setv(label, ChildIndex, note);
    }
    char name[32];
    music_editor_name(world, music, name, sizeof(name));
    snprintf(text, sizeof(text), "%s, %i notes", name, view->count);
    int x = 0;
    for (int i = -1; i < music_editor_instruments && (i < 0 || view->instruments[i]); i++) {
        const char* title_text = i < 0 ? text : instruments[view->instruments[i]].name;
        const entity title = spawn_text(world, prefab_text, parents[1], (int2) { x, 0 }, (float2) { 0, 0.5f },
            music_editor_font, zox_alignment_left, byte2_zero, title_text,
            i < 0 ? editor_color_font : music_editor_color(view, view->instruments[i], 0), color_clear);
        zox_setv(title, Layer, zox_getv(tab, Layer) + 2);
        x += ((int) strlen(title_text) + (i < 0 ? 2 : 1)) * music_editor_font;
    }
}

// the roll's back: its rows (the black keys' darker, a line under each C) and its bars' lines; the keyboard
static void music_editor_draw(ecs* world, entity roll, entity keys, const music_editor_view* view, float end) {
    const int2 size = view->size;
    const float second = music_editor_second * view->zoom;
    TextureData* back = zox_getm(roll, TextureData);
    TextureData* board = zox_getm(keys, TextureData);
    resize_TextureData(back, size.x * size.y);
    resize_TextureData(board, music_editor_keys * size.y);
    for (int y = 0; y < size.y; y++) {
        const int note = music_editor_note_at(view, y + 0.5f - size.y / 2.0f);
        const byte edge = note != music_editor_note_at(view, y - 0.5f - size.y / 2.0f);
        const byte black = note < 0 || music_note_black(note);
        const color row = edge && note % 12 == 0 ? editor_header_outline : black ? editor_window_fill : editor_header_fill;
        int last_bar = -1;
        for (int x = 0; x < size.x; x++) {
            const float seconds = (x + 0.5f - size.x / 2.0f + view->scroll.x) / second;
            const int bar = (int) (seconds / view->seconds);
            back->value[y * size.x + x] = bar != last_bar && x ? editor_header_outline :
                seconds > end ? editor_window_fill : row;
            last_bar = bar;
        }
        for (int x = 0; x < music_editor_keys; x++) {
            const byte dark = black && x < music_editor_keys * 2 / 3;
            // white keys meet at the middle of the black one between them
            const byte line = x == music_editor_keys - 1 || (edge && !black && !music_note_black(note + 11));
            board->value[y * music_editor_keys + x] = dark ? editor_window_fill : line ? editor_color_fonto : editor_color_font;
        }
    }
    zox_setv(roll, TextureSize, size);
    zox_setv(keys, TextureSize, ((int2) { music_editor_keys, size.y }));
    zox_add(roll, TextureDirty);
    zox_add(keys, TextureDirty);
}

// the bars of the notes in view, and the names of the keys there's room for
static void music_editor_bars(ecs* world, entity roll, entity keys, const music_editor_view* view, const ordered_children* notes) {
    const int2 half = { view->size.x / 2, view->size.y / 2 };
    entity_array_d* bars = zox_children_collect(world, roll, zox_id(MusicRollNote));
    for (size_t i = 0; i < bars->size; i++) {
        const int4 base = zox_getv(bars->data[i], PanBase);
        const float x = base.x * view->zoom - view->scroll.x, y = base.y * view->zoom + view->scroll.y;
        if (fabsf(x) > half.x + base.z * view->zoom / 2 || fabsf(y) > half.y + base.w * view->zoom / 2) {
            zox_delete(bars->data[i]);
        }
    }
    dispose_entity_array_d(bars);
    for (int i = 0; i < notes->length; i++) {
        const entity note = notes->value[i];
        const int start = zox_getv(note, NoteStart) * music_editor_second;
        const int width = int_max(3, zox_getv(note, SoundLength) * music_editor_second - 1);
        const int4 base = { start + width / 2, music_editor_note_y(view, zox_getv(note, SoundFrequencyIndex)), width,
            music_editor_row - 2 };
        const int2 at = { pan_scale(base.x, view->zoom), pan_scale(base.y, view->zoom) };
        const int2 size = { int_max(1, pan_scale(width, view->zoom)), int_max(1, pan_scale(base.w, view->zoom)) };
        if (abs(at.x - view->scroll.x) > half.x + size.x / 2 || abs(at.y + view->scroll.y) > half.y + size.y / 2) {
            continue;
        }
        byte has = 0;
        zox_each_linked(world, MusicRollNoteLink, note, bar) {
            has = 1;
        }
        if (!has) {
            const entity bar = spawn_ui(world, prefab_element, roll, float2_half, at, size, int2_single(1));
            zox_add(bar, MusicRollNote);
            zox_link(world, bar, MusicRollNoteLink, note);
            zox_setv(bar, PanBase, base);
            zox_setv(bar, Layer, zox_getv(roll, Layer) + 1 + (base.z < view->seconds * music_editor_second / 2));  // over a pad's
            TextureData pixel = { 0 };
            initialize_TextureData(&pixel, 1);
            pixel.value[0] = music_editor_color(view, zox_getv(note, InstrumentType), 0);
            zox_set_ptr(bar, TextureData, pixel);
            dispose_TextureData(&pixel);
            zox_add(bar, TextureDirty);
        }
    }
    entity_array_d* names = zox_children_collect(world, keys, zox_id(TextData));
    for (size_t i = 0; i < names->size; i++) {
        const int note = zox_getv(names->data[i], ChildIndex);
        zox_setv(names->data[i], LayoutPosition, ((int2) { 3, pan_scale(music_editor_note_y(view, note), view->zoom) }));
        const byte hidden = music_editor_row * view->zoom < (note % 12 ? 9 : 0);
        if (hidden != zox_has(names->data[i], Invisible)) {
            set_children_render_disabled(world, names->data[i], hidden);
        }
    }
    dispose_entity_array_d(names);
    zox_setv(keys, ListScrollY, view->scroll.y);
}

// the notes sounding lit (none at its start, stopped)
static void music_editor_light(ecs* world, entity roll, const music_editor_view* view, double time) {
    entity_array_d* bars = zox_children_collect(world, roll, zox_id(MusicRollNote));
    for (size_t i = 0; i < bars->size; i++) {
        const entity bar = bars->data[i], note = zox_get_link(world, bar, MusicRollNoteLink);
        if (!zox_valid(note)) {
            continue;
        }
        const double start = zox_getv(note, NoteStart);
        const byte lit = time > 0 && start <= time && time < start + zox_getv(note, SoundLength);
        if (lit != zox_has(bar, MusicRollLit)) {
            zox_set_tag(bar, MusicRollLit, lit);
            music_editor_fill(world, bar, music_editor_color(view, zox_getv(note, InstrumentType), lit));
        }
    }
    dispose_entity_array_d(bars);
}

static void music_editor_header_update(ecs* world, entity tab, entity music, music_editor_view* view, double time, double end) {
    const entity button = zox_get_child_by_id(world, tab, zox_id(MusicPlayButton));
    const byte playing = music_editor_playing(world, music);
    if (view->playing != playing) {
        view->playing = playing;
        const entity symbol = zox_get_child_by_id(world, button, zox_id(NodegraphPlaySymbol));
        TextureData pixels = nodegraph_play_pixels(zox_getv(symbol, LayoutSize).x,
            playing ? play_symbol_pause : play_symbol_play);
        zox_set_ptr(symbol, TextureData, pixels);
        dispose_TextureData(&pixels);
        zox_add(symbol, TextureDirty);
    }
    char text[32];
    snprintf(text, sizeof(text), "%i:%02i / %i:%02i", (int) time / 60, (int) time % 60, (int) end / 60, (int) end % 60);
    const entity label = zox_get_child_by_id(world, tab, zox_id(MusicTimeLabel));
    if (label) {
        set_entity_text(world, label, text);
    } else {
        const entity e = spawn_text(world, prefab_text, tab, (int2) { -10, -music_editor_header / 2 }, float2_one,
            music_editor_font, zox_alignment_right, byte2_zero, text, editor_color_font, color_clear);
        zox_setv(e, Layer, zox_getv(tab, Layer) + 2);
        zox_add(e, MusicTimeLabel);
    }
}

static void music_editor_update(ecs* world, entity tab, entity music, music_editor_view* view) {
    const entity roll = zox_get_child_by_id(world, tab, zox_id(MusicRoll));
    const entity keys = zox_get_child_by_id(world, tab, zox_id(MusicRollKeys));
    const entity line = zox_get_child_by_id(world, tab, zox_id(MusicRollLine));
    const int2 whole = zox_getv(tab, LayoutSize);
    const int2 size = { whole.x - music_editor_keys, whole.y - music_editor_header };
    if (!roll || !keys || !line || size.x < 1 || size.y < 1) {
        return;
    }
    const ordered_children notes = zox_get_ordered_children(world, music);
    const entity first = notes.length ? notes.value[0] : 0;
    const byte another = view->first != first || view->count != notes.length;
    if (another) {
        view->first = first;
        view->count = notes.length;
        music_editor_song(world, tab, music, view, &notes);
    }
    const double end = get_music_length(world, music, &notes), time = zox_getv(music, MusicTime);
    const float zoom = zox_getv(roll, ListZoom);
    const int second = music_editor_second * zoom;
    // where it's scrolled: the playhead's page while it plays, never past the song's ends
    int2 scroll = { zox_getv(roll, ListScrollX), zox_getv(roll, ListScrollY) };
    const int now = time * music_editor_second * zoom;
    if (music_editor_playing(world, music) && !zox_get_link(world, roll, PanDraggerLink) && abs(now - scroll.x) > size.x / 2) {
        scroll.x = now + size.x * 2 / 5;
    }
    const int least = size.x / 2, most = int_max(least, (int) (end * second) - size.x / 2 + second);
    const int over = int_max(0, (int) ((view->high - view->low + 1) * music_editor_row * zoom) - size.y + 1) / 2;
    scroll = (int2) { int_clamp(scroll.x, least, most), int_clamp(scroll.y, -over, over) };
    if (scroll.x != zox_getv(roll, ListScrollX) || scroll.y != zox_getv(roll, ListScrollY)) {
        zox_setv(roll, ListScrollX, scroll.x);
        zox_setv(roll, ListScrollY, scroll.y);
    }
    const byte resized = !int2_equals(view->size, size);
    if (resized) {
        const int down = -music_editor_header / 2;
        music_editor_place(world, roll, (int2) { music_editor_keys / 2, down }, size);
        music_editor_place(world, keys, (int2) { -size.x / 2, down }, (int2) { music_editor_keys, size.y });
        music_editor_fill(world, line, editor_color_font);
        // clipped before the time
        const int left = 80, titles = int_max(1, whole.x - left - 13 * music_editor_font);
        music_editor_place(world, zox_get_child_by_id(world, tab, zox_id(MusicTitles)),
            (int2) { left + titles / 2, -music_editor_header / 2 }, (int2) { titles, music_editor_header });
    }
    if (another || resized || view->zoom != zoom || !int2_equals(view->scroll, scroll)) {
        view->size = size;
        view->zoom = zoom;
        view->scroll = scroll;
        music_editor_draw(world, roll, keys, view, end);
        music_editor_bars(world, roll, keys, view, &notes);
        if (another) {
            view->zoom = 0;     // its keys' names can be placed a frame on
        }
    }
    const int x = now - scroll.x;
    music_editor_place(world, line, (int2) { x + music_editor_keys / 2, -music_editor_header / 2 }, (int2) { 2, size.y });
    zox_set_tag(line, Invisible, abs(x) > size.x / 2);
    music_editor_light(world, roll, view, time);
    music_editor_header_update(world, tab, music, view, time, end);
}

void music_editor_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_out(MusicEditorView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, music);
        zox_sys_o(MusicEditorView, view);
        if (!zox_valid(music->value)) {
            zox_delete(e);      // its realm went
            continue;
        }
        music_editor_update(world, e, music->value, &view->value);
    }
    zox_sys_on_end();
} zoxd_system(music_editor_system);
