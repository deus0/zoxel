// sound graphs run by their stacks (nodes/fun/stack.c): every node's signal in order, the last one's the sound

// what a node's input reads: another node's signal, or one number for every sample
typedef struct {
    const float* samples;
    float value;
} SoundSignal;

static inline float sound_signal_at(const SoundSignal* signal, uint j) {
    return signal->samples ? signal->samples[j] : signal->value;
}

// signals: each step's, length samples each; only steps before run's own are made
static SoundSignal sound_input(const StackRun* run, entity role, const float* signals, uint length, float fallback) {
    ecs* world = run->world;
    const entity source = stack_input_source(run, role);
    if (source && zox_has(source, NodeOutput)) {
        const entity node = zox_get_parent(world, source);
        for (const StackStep* step = run->stack->steps; step < run->step; step++) {
            if (step->node == node) {
                return (SoundSignal) { signals + (step - run->stack->steps) * length, 0 };
            }
        }
        zox_loge("[sound_input] [%s]'s input [%s] reads a node after it", zox_getn(run->step->node), zox_get_name(role));
        return (SoundSignal) { NULL, fallback };
    }
    const float* value = stack_input(run, role, zox_id(FloatValue));
    return (SoundSignal) { NULL, value ? *value : fallback };
}

// one node's signal; 0 if it isn't a sound node
static byte sound_step(const StackRun* run, float frequency, const float* signals, float* samples, uint length) {
    ecs* world = run->world;
    const entity node = run->step->node;
    const SoundSignal amplitude = sound_input(run, zox_id(PinAmplitude), signals, length, 1);
    if (zox_has(node, OscillatorNode)) {
        const SoundSignal harmonic = sound_input(run, zox_id(PinHarmonic), signals, length, 1);
        const SoundSignal phase = sound_input(run, zox_id(PinPhase), signals, length, 0);
        for (uint j = 0; j < length; j++) {
            const float time = j / sample_rate_f;
            samples[j] = sound_signal_at(&amplitude, j) * (float) sin(2 * sound_signal_at(&harmonic, j) * M_PI * time *
                frequency + sound_signal_at(&phase, j));
        }
        return 1;
    }
    if (zox_has(node, SoundOutputNode)) {
        const SoundSignal sound = sound_input(run, zox_id(PinSound), signals, length, 0);
        for (uint j = 0; j < length; j++) {
            samples[j] = sound_signal_at(&sound, j);
        }
        return 1;
    }
    if (zox_has(node, SoundMixNode)) {
        const SoundSignal a = sound_input(run, zox_id(PinA), signals, length, 0);
        const SoundSignal b = sound_input(run, zox_id(PinB), signals, length, 0);
        const SoundSignal c = sound_input(run, zox_id(PinC), signals, length, 0);
        for (uint j = 0; j < length; j++) {
            samples[j] = sound_signal_at(&amplitude, j) *
                (sound_signal_at(&a, j) + sound_signal_at(&b, j) + sound_signal_at(&c, j));
        }
        return 1;
    }
    return 0;
}

// every step's signal of a graph at a frequency, one after the other, the last the sound (freed by the caller); NULL if it
//  isn't compiled (graph_stack, on the main thread) or a node isn't a sound's
float* sound_graph_signals(ecs* world, entity graph, float frequency, uint length) {
    const GraphStack* stack = zox_valid(graph) ? zox_get(graph, GraphStack) : NULL;
    if (!stack || !stack->count || stack->graph != graph || !length) {
        return NULL;
    }
    float* signals = malloc(stack->count * length * sizeof(float));
    StackRun run = { .world = world, .stack = stack };
    for (byte i = 0; i < stack->count; i++) {
        run.step = &stack->steps[i];
        if (!sound_step(&run, frequency, signals, signals + i * length, length)) {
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
