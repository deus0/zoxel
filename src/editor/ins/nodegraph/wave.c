// A sound graph's steps in its nodes: each one's wave under its pins. It's a button: over it a play symbol, clicked it
//  plays the sound as far as that node, clicked again pauses it (a pause symbol while it plays)
//  - the samples are its preview's (sounds' spawn_sound_preview), so an edit draws them again; one playing as it's edited
//    starts again with the edit, one paused goes
//  - a window plays one at a time (its NodegraphSoundLink, the sound's own its node)
#define nodegraph_wave_whole 46             // its rows for the whole of it, the rest its shape close up
#define nodegraph_wave_close 0.01f          // seconds, from its middle
#define nodegraph_play_size 44              // the symbol
#define nodegraph_sound_volume 0.4f
#define nodegraph_sound_stop 0.1            // seconds it eases out in, then it's deleted
static const color nodegraph_wave_middle = { 70, 78, 92, 255 };
static const color nodegraph_play_back = { 14, 18, 28, 225 };

// an element of its own pixels in parent's middle
static entity spawn_nodegraph_pixels(ecs* world, entity parent, int2 size, byte layer, const TextureData* pixels) {
    const entity e = spawn_ui(world, prefab_element, parent, float2_half, int2_zero, size, size);
    zox_setv(e, Layer, layer);
    zox_set_ptr(e, TextureData, *pixels);
    zox_add(e, TextureDirty);
    return e;
}

static void nodegraph_draw_wave(color* pixels, int2 size, const float* samples, int count, float peak, color tint) {
    float low, high;
    for (int x = 0; x < size.x; x++) {
        wave_column(samples, 1, count, x, size.x, &low, &high);
        pixels[size.y / 2 * size.x + x] = nodegraph_wave_middle;
        const int from = (int) ((1 + low / peak) * (size.y - 1) / 2), to = (int) ((1 + high / peak) * (size.y - 1) / 2);
        for (int y = from; y <= to; y++) {
            pixels[y * size.x + x] = tint;
        }
    }
}

// the whole of it, its shape close up below
static TextureData nodegraph_wave_pixels(const SoundData* sound, int2 size) {
    TextureData data = { 0 };
    initialize_TextureData(&data, size.x * size.y);
    memset(data.value, 0, data.length * sizeof(color));
    float peak = 1;     // past full: scaled to fit
    for (uint j = 0; j < sound->length; j++) {
        peak = fmaxf(peak, fabsf(sound->value[j]));
    }
    const int close = int_min(sound->length, (int) (nodegraph_wave_close * sound_sample_rate));
    const int below = size.y - nodegraph_wave_whole;
    nodegraph_draw_wave(data.value + below * size.x, (int2) { size.x, nodegraph_wave_whole }, sound->value, sound->length,
        peak, nodegraph_socket_color);
    nodegraph_draw_wave(data.value, (int2) { size.x, below - 2 }, sound->value + (sound->length - close) / 2, close, peak,
        nodegraph_chosen_color);
    return data;
}

// a triangle, or two bars, on a disc
enum { play_symbol_play, play_symbol_pause, play_symbol_stop };

static TextureData nodegraph_play_pixels(int side, byte symbol) {
    TextureData data = { 0 };
    initialize_TextureData(&data, side * side);
    for (int i = 0; i < side * side; i++) {
        const float x = (i % side + 0.5f) / side * 2 - 1, y = (i / side + 0.5f) / side * 2 - 1;
        const byte lit = symbol == play_symbol_pause ? fabsf(y) < 0.45f && fabsf(fabsf(x) - 0.25f) < 0.13f :
            symbol == play_symbol_stop ? fabsf(x) < 0.4f && fabsf(y) < 0.4f :
            x > -0.3f && fabsf(y) < (0.55f - x) * 0.6f;
        data.value[i] = lit ? nodegraph_socket_color : x * x + y * y < 1 ? nodegraph_play_back : empty_color;
    }
    return data;
}

// the room under a node's rows its step takes
static int nodegraph_preview_room(ecs* world, entity graph, byte selected) {
    return zox_has(graph, SoundGraph) ? nodegraph_wave_size.y : nodegraph_view_icon * (1 + selected);
}

static byte nodegraph_playing(ecs* world, entity window, entity node) {
    const entity sound = zox_valid(window) ? zox_get_link(world, window, NodegraphSoundLink) : 0;
    return zox_valid(sound) && zox_get_link(world, sound, NodegraphSoundLink) == node && !zox_has(sound, SoundPaused);
}

// a wave's symbol: what a click does, shown while it's pointed at or playing
static void nodegraph_play_show(ecs* world, entity button, byte pointed) {
    const entity symbol = zox_get_child_by_id(world, button, zox_id(NodegraphPlaySymbol));
    if (!symbol) {
        return;
    }
    const byte playing = nodegraph_playing(world, zox_get_parent_by_id(world, button, zox_id(NodegraphUI)),
        zox_get_link(world, button, NodegraphSoundLink));
    TextureData pixels = nodegraph_play_pixels(nodegraph_play_size, playing);
    zox_set_ptr(symbol, TextureData, pixels);
    dispose_TextureData(&pixels);
    zox_add(symbol, TextureDirty);
    set_icon_overlay_visible(world, symbol, pointed || playing);
}

static void nodegraph_play_select_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        nodegraph_play_show(world, it->entities[i], 1);
    }
}

static void nodegraph_play_deselect_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        nodegraph_play_show(world, it->entities[i], 0);
    }
}

// what's playing changed (not a redraw: a value may be being typed in)
static void nodegraph_play_refresh(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (!list) {
        return;
    }
    entity_array_d* buttons = zox_children_collect(world, list, zox_id(NodegraphPlay));
    for (size_t i = 0; i < buttons->size; i++) {
        const byte state = zox_getv(buttons->data[i], SelectState);
        nodegraph_play_show(world, buttons->data[i], state >= zox_state_select_trigger && state <= zox_state_select_idle);
    }
    dispose_entity_array_d(buttons);
}

// till a sound's played (its mixer deletes it)
static void nodegraph_sound_wait(ecs* world, entity window, entity sound) {
    if (zox_valid(sound)) {
        delay_event2(world, &nodegraph_sound_wait, window, sound, 0.1);
    } else {
        nodegraph_play_refresh(world, window);
    }
}

// window plays sound in place of what it did, which eases out (0 for none)
//  - linked over the old: an unlink in the same frame took the new link too
static void nodegraph_sound_set(ecs* world, entity window, entity sound) {
    const entity old = zox_get_link(world, window, NodegraphSoundLink);
    if (zox_valid(old)) {
        zox_add(old, SoundPaused);
        zox_setv(old, DestroyInTime, nodegraph_sound_stop);
    }
    zox_set_link(world, window, NodegraphSoundLink, sound);
}

static void nodegraph_sound_play(ecs* world, entity window, entity node) {
    const entity snapshot = find_node_snapshot(world, zox_get_link(world, window, NodegraphPreviewLink), node);
    const SoundData* data = snapshot ? zox_get(snapshot, SoundData) : NULL;
    if (!data) {
        nodegraph_sound_set(world, window, 0);
        return;
    }
    const entity sound = spawn_sound_filepath(world, prefab_sound, data->value, data->length,
        data->length / (float) sound_sample_rate);
    zox_setv(sound, SoundVolume, nodegraph_sound_volume);
    zox_set_parent_non_fragment(world, sound, window);
    zox_link(world, sound, NodegraphSoundLink, node);
    nodegraph_sound_set(world, window, sound);
    zox_add(sound, Dirty);
    delay_event2(world, &nodegraph_sound_wait, window, sound, 0.1);
}

// a new preview: what was playing is its old one's
static void nodegraph_sound_renew(ecs* world, entity window) {
    const entity sound = zox_get_link(world, window, NodegraphSoundLink);
    if (!zox_valid(sound)) {
        return;
    }
    if (zox_has(sound, SoundPaused)) {
        nodegraph_sound_set(world, window, 0);
    } else {
        nodegraph_sound_play(world, window, zox_get_link(world, sound, NodegraphSoundLink));
    }
}

static void button_event_nodegraph_play(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity node = zox_get_link(world, event.clicked, NodegraphSoundLink);
    if (!window || !zox_valid(node)) {
        return;
    }
    const entity sound = zox_get_link(world, window, NodegraphSoundLink);
    if (zox_valid(sound) && zox_get_link(world, sound, NodegraphSoundLink) == node) {
        zox_set_tag(sound, SoundPaused, !zox_has(sound, SoundPaused));
    } else {
        nodegraph_sound_play(world, window, node);
    }
    delay_event(world, &nodegraph_play_refresh, window, 0);
}

// a node's wave at at, size with its well's edge
static void spawn_nodegraph_wave(ecs* world, entity list, entity node, const SoundData* sound, int2 at, int2 size) {
    const entity role = zox_id(PanelInset);
    const entity button = spawn_uic(world, prefab_nodegraph_wave, list, float2_half, at, size, size, style_fill(world, role),
        style_outline(world, role));
    link_element_style(world, button, role);
    nodegraph_view_layer(world, list, button, 3);
    zox_link(world, button, NodegraphSoundLink, node);
    zox_setv(button, ClickEvent, &button_event_nodegraph_play);
    const byte layer = zox_getv(list, Layer);
    TextureData pixels = nodegraph_wave_pixels(sound, (int2) { size.x - 8, size.y - 8 });
    spawn_nodegraph_pixels(world, button, (int2) { size.x - 8, size.y - 8 }, layer + 4, &pixels);
    dispose_TextureData(&pixels);
    const byte playing = nodegraph_playing(world, zox_get_parent_by_id(world, list, zox_id(NodegraphUI)), node);
    pixels = nodegraph_play_pixels(nodegraph_play_size, playing);
    const entity symbol = spawn_nodegraph_pixels(world, button, int2_single(nodegraph_play_size), layer + 5, &pixels);
    dispose_TextureData(&pixels);
    zox_add(symbol, NodegraphPlaySymbol);
    set_icon_overlay_visible(world, symbol, playing);
}
