// The music editor: a tab over the view (docks/fun/tabs.c) showing a music's notes as a piano roll, view only
//  - a keyboard down the left, pitch up, time across: a bar a note, from its start as long as it's held, coloured by its
//    instrument; the wheel zooms, right drag pans (ui fun/pan.c)
//  - its header: play and pause, stop, the song, its instruments in their colours, the time
//  - played by the music itself (MusicEnabled, MusicTime) in place of the game's (music_solo), given back as it closes
//  - its parts are spawned here, placed and drawn as it plays by music_editor_system (sys/music.c)
#define music_editor_header 32
#define music_editor_keys 52
#define music_editor_font 12
#define music_editor_row 12             // a note's height at zoom 1
#define music_editor_second 48          // a second's width at zoom 1

// an instrument's colour: the theme's accent, its hue turned evenly round the song's instruments
static color music_editor_color(const music_editor_view* view, byte instrument, byte lit) {
    int index = 0, count = 0;
    while (count < music_editor_instruments && view->instruments[count]) {
        index = view->instruments[count] == instrument ? count : index;
        count++;
    }
    const float hue = color_to_hue(editor_hover_fill) + 360.0f * index / int_max(1, count);
    return hsv_to_color((float3) { fmodf(hue, 360), lit ? 22 : 62, lit ? 100 : 78 });
}

// a song by its style, a town's too, the menu's theme or one from a file
static void music_editor_name(ecs* world, entity music, char* name, uint size) {
    if (zox_has(music, MenuTheme) || !zox_has(music, MusicStyle)) {
        snprintf(name, size, "%s", zox_has(music, MenuTheme) ? "menu theme" : "song");
    } else {
        snprintf(name, size, "%s%s", song_styles[zox_getv(music, MusicStyle)].name, zox_getv(music, MusicCalm) ? " town" : "");
    }
}

static byte music_editor_playing(ecs* world, entity music) {
    return zox_getv(music, MusicEnabled) != 0;
}

static void button_event_music_play(ecs* world, ClickEventData event) {
    const entity music = zox_getv(zox_get_parent(world, event.clicked), Target);
    if (!zox_valid(music)) {
        return;
    }
    if (music_editor_playing(world, music)) {
        music_pause(world, music, 1);
    } else {
        music_solo(world, local_game, music);
    }
}

static void button_event_music_stop(ecs* world, ClickEventData event) {
    const entity music = zox_getv(zox_get_parent(world, event.clicked), Target);
    if (zox_valid(music)) {
        music_stop(world, music);
    }
}

static entity spawn_music_editor_button(ecs* world, entity tab, int x, byte layer, byte symbol, ClickEvent on_click) {
    const int2 size = { 30, 24 };
    const entity button = spawn_styled_panel_button(world, tab, "", (int2) { x, -music_editor_header / 2 }, size,
        zox_alignment_centre, music_editor_font, zox_id(PanelCaption)).x;
    zox_setv(button, Anchor, ((float2) { 0, 1 }));
    zox_setv(button, Layer, layer);
    zox_setv(button, ClickEvent, on_click.value);
    TextureData pixels = nodegraph_play_pixels(size.y - 4, symbol);
    zox_add(spawn_nodegraph_pixels(world, button, int2_single(size.y - 4), layer + 1, &pixels), NodegraphPlaySymbol);
    dispose_TextureData(&pixels);
    return button;
}

// opens music on the canvas, or picks the tab it has
void open_music_editor(ecs* world, entity canvas, entity music) {
    const entity open = dock_tab_find(world, canvas, music);
    if (open) {
        dock_tab_select(world, canvas, open);
        return;
    }
    const byte layer = dock_tab_layer;
    const entity tab = spawn_uic(world, prefab_element_frame, canvas, float2_half, int2_zero, int2_single(1), int2_single(1),
        editor_header_fill, editor_header_outline);
    zox_set_unique_name(tab, "music_editor");
    zox_setv(tab, FrameCorner, 0);
    zox_setv(tab, Target, music);
    zox_set(tab, MusicEditorView, { { .count = -1 } });
    zox_add(tab, MusicEditor);
    const entity roll = spawn_ui(world, prefab_element, tab, float2_half, int2_zero, int2_single(1), int2_single(1));
    make_list_pannable(world, roll);
    zox_add(roll, MusicRoll);
    zox_add(roll, Mask);
    zox_setv(roll, Layer, layer + 1);
    const entity line = spawn_ui(world, prefab_element, tab, float2_half, int2_zero, int2_single(1), int2_single(1));
    zox_add(line, MusicRollLine);
    zox_setv(line, Layer, layer + 4);
    const entity keys = spawn_ui(world, prefab_element, tab, float2_half, int2_zero, int2_single(1), int2_single(1));
    zox_add(keys, MusicRollKeys);
    zox_add(keys, Mask);
    zox_setv(keys, ListScrollX, 0);
    zox_setv(keys, ListScrollY, 0);
    zox_setv(keys, Layer, layer + 5);
    const entity titles = spawn_ui(world, prefab_layout2, tab, (float2) { 0, 1 }, int2_zero, int2_single(1), int2_single(1));
    zox_add(titles, MusicTitles);
    zox_add(titles, Mask);
    const entity play = spawn_music_editor_button(world, tab, 21, layer + 1, play_symbol_play,
        (ClickEvent) { button_event_music_play });
    zox_add(play, MusicPlayButton);
    spawn_music_editor_button(world, tab, 55, layer + 1, play_symbol_stop, (ClickEvent) { button_event_music_stop });
    char name[32];
    music_editor_name(world, music, name, sizeof(name));
    dock_tab_open(world, canvas, tab, name);
}

// the inspector's row on a music, or a note of one
void button_event_open_music(ecs* world, ClickEventData event) {
    const entity canvas = zox_get_parent_by_id(world, event.clicked, zox_id(Canvas));
    entity music = zox_getv(event.clicked, Target);
    if (zox_valid(music) && zox_has(music, Note)) {
        music = zox_get_parent(world, music);
    }
    if (zox_valid(canvas) && zox_valid(music) && zox_has(music, Music)) {
        open_music_editor(world, canvas, music);
    }
}

// closed: the game's music back
static void music_editor_closed_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Target, music);
        if (zox_valid(music->value)) {
            music_solo_end(world, music->value);
        }
    }
}
