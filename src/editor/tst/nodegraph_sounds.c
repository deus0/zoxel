// tst: nodegraph_sounds, a sound graph's nodes each show their wave, a play button of the sound as far as them
//  - a graph: a slow "wobble" at 0.3, a "tone" at 0.8, an output of the tone
//  - a wave a node; the mouse over the tone's: its symbol shown, the others' not (tst/nodegraph_sounds.bmp to look at)
//  - clicked: the tone's own samples play; again: paused; again: goes on; the output's clicked: that plays in its place
//  - the wobble wired over the tone's amplitude (a number): drawn again, what plays starts again as the edit sounds
//  - the window closed: nothing left playing
//  - run: bash bsh/tst.sh nodegraph_sounds
static float zox_tst_ngs_peak(ecs* world, entity e) {
    const SoundData* data = zox_valid(e) ? zox_get(e, SoundData) : NULL;
    float peak = 0;
    for (uint j = 0; data && j < data->length; j++) {
        peak = fmaxf(peak, fabsf(data->value[j]));
    }
    return peak;
}

// node's wave in the view, 0 till it's drawn
static entity zox_tst_ngs_wave(ecs* world, entity list, entity node) {
    entity_array_d* waves = zox_children_collect(world, list, zox_id(NodegraphPlay));
    entity found = 0;
    for (size_t i = 0; i < waves->size; i++) {
        found = zox_get_link(world, waves->data[i], NodegraphSoundLink) == node ? waves->data[i] : found;
    }
    dispose_entity_array_d(waves);
    return found;
}

static byte zox_tst_ngs_shown(ecs* world, entity wave) {
    const entity symbol = wave ? zox_get_child_by_id(world, wave, zox_id(NodegraphPlaySymbol)) : 0;
    return symbol && zox_getv(symbol, Alpha) > 0;
}

// a wave clicked once it's there and no redraw waits (a click across one is lost); 1 once clicked
static byte zox_tst_ngs_click(ecs* world, entity window, entity wave) {
    if (!wave || zox_getv(window, NodegraphRedraw)) {
        return 0;
    }
    on_element_clicked(world, dbg_player, wave);
    return 1;
}

static byte zox_tst_nodegraph_sounds_ready(ecs* world) {
    static entity canvas, window, list, graph, wobble, tone, output, sound;
    static int step, frames;
    static byte clicked;
    static int2 point;
    zox_tst_progress(step);
    frames++;
    if (step == 0 && !zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    const entity playing = step > 1 && zox_valid(window) ? zox_get_link(world, window, NodegraphSoundLink) : 0;
    switch (step) {
        case 0: {
            // played as with an audio device (tests open none, so it stays at its start)
            nosounds = 0;
            audio_enabled = 1;
            canvas = get_editor_canvas(world);
            graph = spawn_sound_graph(world, "tst_sounds");
            entity last = 0;
            wobble = sound_graph_oscillator(world, graph, &last, 5 / sound_preview_frequency, 0.3f, 0);
            tone = sound_graph_oscillator(world, graph, &last, 1, 0.8f, 0);
            sound_graph_output(world, graph, &last, tone);
            output = last;
            window = spawn_nodegraph_window(world, canvas, graph);
            break;
        }
        case 1: {
            zox_tst_waiting = "a wave in each node";
            list = window ? get_editor_window_list(world, window) : 0;
            const entity wave = list ? zox_tst_ngs_wave(world, list, tone) : 0;
            if (!wave || frames < 8 || !zox_tst_ngs_wave(world, list, wobble) || !zox_tst_ngs_wave(world, list, output)) {
                return 0;
            }
            zox_tst_check(!zox_tst_ngs_shown(world, wave), "a play symbol's shown with nothing pointing at it");
            break;
        }
        case 2: {
            zox_tst_waiting = "the tone's wave under the mouse, its symbol shown";
            const entity wave = zox_tst_ngs_wave(world, list, tone);
            if (!wave || !zox_tst_ui_pointer_position(world, canvas, wave, &point)) {
                return 0;
            }
            zox_tst_mouse(point, 0);
            if (frames < 8 || !zox_tst_ngs_shown(world, wave)) {
                return 0;
            }
            zox_tst_check(!zox_tst_ngs_shown(world, zox_tst_ngs_wave(world, list, output)), "the output's symbol is shown too");
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("nodegraph_sounds.bmp"));
            break;
        }
        case 3:
            zox_tst_waiting = "the tone's wave clicked, playing";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            if (!playing) {
                clicked = clicked || zox_tst_ngs_click(world, window, zox_tst_ngs_wave(world, list, tone));
                return 0;
            }
            sound = playing;
            zox_tst_check(zox_get_link(world, sound, NodegraphSoundLink) == tone, "it plays another node's sound");
            zox_tst_check(fabsf(zox_tst_ngs_peak(world, sound) - 0.8f) < 0.01f, "it peaks at [%.2f], not the tone's 0.8",
                zox_tst_ngs_peak(world, sound));
            break;
        case 4:
            zox_tst_waiting = "clicked again, paused";
            if (!zox_has(sound, SoundPaused)) {
                clicked = clicked || zox_tst_ngs_click(world, window, zox_tst_ngs_wave(world, list, tone));
            }
            if (!zox_has(sound, SoundPaused)) {
                return 0;
            }
            zox_tst_check(zox_has(sound, SoundPlaying) && playing == sound, "pausing it ended it");
            break;
        case 5:
            zox_tst_waiting = "clicked again, going on";
            if (zox_has(sound, SoundPaused)) {
                clicked = clicked || zox_tst_ngs_click(world, window, zox_tst_ngs_wave(world, list, tone));
            }
            if (zox_has(sound, SoundPaused)) {
                return 0;
            }
            zox_tst_check(playing == sound, "it's another sound");
            break;
        case 6:
            zox_tst_waiting = "the output's wave clicked, playing in its place";
            if (playing == sound) {
                clicked = clicked || zox_tst_ngs_click(world, window, zox_tst_ngs_wave(world, list, output));
                return 0;
            }
            if (!playing || zox_valid(sound)) {
                return 0;   // the tone's eases out, then goes
            }
            zox_tst_check(zox_get_link(world, playing, NodegraphSoundLink) == output, "it isn't the output's");
            sound = playing;
            zox_tst_check(nodegraph_wire(world, find_node_pin(world, tone, zox_id(NodeInput), zox_id(PinAmplitude)),
                find_node_pin(world, wobble, zox_id(NodeOutput), zox_id(PinSound))), "a number's input won't take a sound");
            nodegraph_window_preview(world, window, graph, 0);
            break;
        case 7: {
            zox_tst_waiting = "the edit playing";
            if (!playing || playing == sound) {
                return 0;
            }
            const float peak = zox_tst_ngs_peak(world, playing);
            zox_tst_check(zox_get_link(world, playing, NodegraphSoundLink) == output && fabsf(peak - 0.3f) < 0.02f,
                "after the edit it peaks at [%.2f], not the wobble's 0.3", peak);
            sound = playing;
            zox_delete(window);
            break;
        }
        default:
            zox_tst_waiting = "the window gone, its sound too";
            if (zox_valid(window) || zox_valid(sound)) {
                return 0;
            }
            zox_tst_mouse_end();
            zox_delete(graph);
            return 1;
    }
    step++;
    frames = clicked = 0;
    return 0;
}
