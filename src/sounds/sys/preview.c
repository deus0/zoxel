// a sound graph's preview (add_node_preview: the editor's graph view, the nodegraph tool): a second of it at a3, each
//  step's signal a snapshot (its SoundData), the last the sound; 0 for another graph, or one that doesn't run
//  - the editor draws and plays them (editor/ins/nodegraph/wave.c), the tool saves them (tool/_.c)
//  - one past full scale (an envelope for a cutoff) is brought down to it, so it plays and saves uncut
#define sound_preview_frequency 220.0f
#define sound_preview_fade 0.01f    // seconds, in and out: a base sound has no envelope of its own
#define sound_preview_full 0.95f

entity spawn_sound_preview(ecs* world, entity graph, entity holder, lint seed) {
    (void) seed;
    if (!zox_valid(graph) || !zox_has(graph, SoundGraph) || !zox_has(graph, GraphStack)) {
        return 0;
    }
    const GraphStack* stack = graph_stack(world, graph);
    float* signals = sound_graph_signals(world, graph, sound_preview_frequency, sound_sample_rate);
    if (!signals) {
        return 0;
    }
    const entity e = zox_new();
    zox_add(e, StackSnapshots);
    if (holder) {
        zox_set_parent_non_fragment(world, e, holder);
    }
    const int fade = sound_preview_fade * sound_sample_rate;
    for (int step = 0; step < stack->count; step++) {
        SoundData data = { sound_sample_rate, soundpool_alloc(sound_sample_rate) };
        const float* signal = signals + step * sound_sample_rate;
        float peak = 0;
        for (int j = 0; j < sound_sample_rate; j++) {
            peak = fmaxf(peak, fabsf(signal[j]));
        }
        const float level = peak > 1 ? sound_preview_full / peak : 1;
        for (int j = 0; j < sound_sample_rate; j++) {
            data.value[j] = signal[j] * level;
        }
        for (int j = 0; j < fade; j++) {
            data.value[j] *= (float) j / fade;
            data.value[sound_sample_rate - 1 - j] *= (float) j / fade;
        }
        const entity snapshot = spawn_node_snapshot(world, e, stack->steps[step].node);
        zox_set_ptr(snapshot, SoundData, data);
    }
    free(signals);
    return e;
}
