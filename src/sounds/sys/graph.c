// sound graphs run by their stacks (nodes/fun/stack.c): every node's signal in order (sys/graph_nodes.c), the last one's
//  the sound

// every step's signal of a graph at a frequency, one after the other, the last the sound (freed by the caller); NULL if it
//  isn't compiled (graph_stack, on the main thread) or a node isn't a sound's
float* sound_graph_signals(ecs* world, entity graph, float frequency, uint length) {
    const GraphStack* stack = zox_valid(graph) ? zox_get(graph, GraphStack) : NULL;
    if (!stack || !stack->count || stack->graph != graph || !length) {
        return NULL;
    }
    float* signals = malloc(stack->count * length * sizeof(float));
    StackRun run = { .world = world, .stack = stack };
    const SoundStep step = { &run, signals, frequency, length };
    for (byte i = 0; i < stack->count; i++) {
        run.step = &stack->steps[i];
        if (!sound_step(&step, signals + i * length)) {
            free(signals);
            return NULL;
        }
    }
    return signals;
}

// samples made by graph at a frequency; 0 if it didn't run
byte sound_graph_samples(ecs* world, entity graph, float frequency, float* samples, uint length) {
    float* signals = samples ? sound_graph_signals(world, graph, frequency, length) : NULL;
    if (!signals) {
        return 0;
    }
    memcpy(samples, signals + (zox_get(graph, GraphStack)->count - 1) * length, length * sizeof(float));
    free(signals);
    return 1;
}

// Generates the base sounds of instruments with a graph (NodeGraphLink), the others' are instrument_generate_system's
void instrument_graph_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_budget(instrument_graph, zox_disable_process_skips ? 1000000 : zox_instrument_budget_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(InstrumentType);
    zox_sys_in(SoundFrequency);
    zox_sys_in(SoundData);
    zox_sys_out(SoundPeaks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(InstrumentType, instrumentType);
        zox_sys_i(SoundFrequency, frequency);
        zox_sys_i(SoundData, soundData);
        zox_sys_o(SoundPeaks, peaks);
        if (zox_sys_budget_spent(instrument_graph)) {
            continue;
        }
        zox_sys_budget_start(instrument_graph);
        if (!sound_graph_samples(world, zox_get_link(world, e, NodeGraphLink), frequency->value,
            soundData->value, soundData->length))
        {
            zox_loge("[instrument_graph_system] [%s]'s graph didn't run, made by its function", instruments[instrumentType->value].name);
            instrument_base_samples(instrumentType->value, frequency->value, soundData->value, soundData->length);
        }
        sound_block_peaks(peaks, soundData->value, soundData->length);
        zox_remove(e, GenerateInstrumentGraph);
        zox_sys_budget_end(instrument_graph);
        zox_sys_increment();
    }
    zox_sys_on_end();
} zoxd_system(instrument_graph_system);
