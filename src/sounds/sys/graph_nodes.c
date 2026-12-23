// what each kind of sound node does (com/_.c), a function each: its samples from its inputs' (sys/graph.c runs them)

// what a node's input reads: another node's signal, or one number for every sample
typedef struct {
    const float* samples;
    float value;
} SoundSignal;

static inline float sound_signal_at(const SoundSignal* signal, uint j) {
    return signal->samples ? signal->samples[j] : signal->value;
}

// a node as it runs
typedef struct {
    const StackRun* run;
    const float* signals;   // each step's, length samples each; only steps before its own are made
    float frequency;        // the base's pitch
    uint length;
} SoundStep;

static SoundSignal sound_input(const SoundStep* step, entity role, float fallback) {
    const StackRun* run = step->run;
    ecs* world = run->world;
    const entity source = stack_input_source(run, role);
    if (source && zox_has(source, NodeOutput)) {
        const entity node = zox_get_parent(world, source);
        for (const StackStep* made = run->stack->steps; made < run->step; made++) {
            if (made->node == node) {
                return (SoundSignal) { step->signals + (made - run->stack->steps) * step->length, 0 };
            }
        }
        zox_loge("[sound_input] [%s]'s input [%s] reads a node after it", zox_getn(run->step->node), zox_get_name(role));
        return (SoundSignal) { NULL, fallback };
    }
    const float* value = stack_input(run, role, zox_id(FloatValue));
    return (SoundSignal) { NULL, value ? *value : fallback };
}

// a sine at its pitch input (role) times frequency: a moving pitch adds its phase up a sample at a time
static void sound_sine(const SoundStep* step, entity role, float frequency, float* samples) {
    const SoundSignal amplitude = sound_input(step, zox_id(PinAmplitude), 1);
    const SoundSignal pitch = sound_input(step, role, 1);
    const SoundSignal phase = sound_input(step, zox_id(PinPhase), 0);
    double turned = 0;      // cycles
    for (uint j = 0; j < step->length; j++) {
        const float time = j / sample_rate_f;
        const double angle = pitch.samples ? 2 * M_PI * turned : 2 * pitch.value * M_PI * time * frequency;
        samples[j] = sound_signal_at(&amplitude, j) * (float) sin(angle + sound_signal_at(&phase, j));
        if (pitch.samples) {
            turned = synth_advance(turned, frequency * pitch.samples[j] / sample_rate_f);
        }
    }
}

// a saw, or a pulse
static void sound_edged(const SoundStep* step, byte is_pulse, float* samples) {
    const SoundSignal amplitude = sound_input(step, zox_id(PinAmplitude), 1);
    const SoundSignal harmonic = sound_input(step, zox_id(PinHarmonic), 1);
    const SoundSignal phase = sound_input(step, zox_id(PinPhase), 0);
    const SoundSignal width = sound_input(step, zox_id(PinPulseWidth), 0.5f);
    double turned = 0;      // cycles
    for (uint j = 0; j < step->length; j++) {
        const float dt = step->frequency * sound_signal_at(&harmonic, j) / sample_rate_f;
        const float cycle = (float) synth_advance(turned, sound_signal_at(&phase, j) / (2 * M_PI));
        samples[j] = sound_signal_at(&amplitude, j) *
            (is_pulse ? synth_pulse(cycle, dt, sound_signal_at(&width, j)) : synth_saw(cycle, dt));
        turned = synth_advance(turned, dt);
    }
}

static void sound_noise_samples(const SoundStep* step, float* samples) {
    const SoundSignal amplitude = sound_input(step, zox_id(PinAmplitude), 1);
    const SoundSignal seed = sound_input(step, zox_id(PinSeed), 0);
    for (uint j = 0; j < step->length; j++) {
        samples[j] = sound_signal_at(&amplitude, j) * ambient_noise_seeded(j / sample_rate_f, sound_signal_at(&seed, j));
    }
}

static void sound_envelope(const SoundStep* step, float* samples) {
    const SoundSignal from = sound_input(step, zox_id(PinFrom), 1);
    const SoundSignal to = sound_input(step, zox_id(PinTo), 0);
    const SoundSignal seconds = sound_input(step, zox_id(PinTime), 1);
    const SoundSignal delay = sound_input(step, zox_id(PinDelay), 0);
    for (uint j = 0; j < step->length; j++) {
        const float time = fmaxf(0, j / sample_rate_f - sound_signal_at(&delay, j));
        const float left = expf(-time / fmaxf(sound_signal_at(&seconds, j), 1 / sample_rate_f));
        const float end = sound_signal_at(&to, j);
        samples[j] = end + (sound_signal_at(&from, j) - end) * left;
    }
}

static void sound_filter(const SoundStep* step, byte is_band, float* samples) {
    const SoundSignal sound = sound_input(step, zox_id(PinSound), 0);
    const SoundSignal cutoff = sound_input(step, zox_id(PinCutoff), 1);
    const SoundSignal resonance = sound_input(step, zox_id(PinResonance), 1);
    SynthFilter filter = { 0 };
    for (uint j = 0; j < step->length; j++) {
        synth_filter(&filter, sound_signal_at(&sound, j), step->frequency * sound_signal_at(&cutoff, j),
            fmaxf(sound_signal_at(&resonance, j), 0.1f));
        samples[j] = is_band ? filter.band : filter.low;
    }
}

static void sound_mix(const SoundStep* step, float* samples) {
    const SoundSignal amplitude = sound_input(step, zox_id(PinAmplitude), 1);
    const SoundSignal a = sound_input(step, zox_id(PinA), 0);
    const SoundSignal b = sound_input(step, zox_id(PinB), 0);
    const SoundSignal c = sound_input(step, zox_id(PinC), 0);
    for (uint j = 0; j < step->length; j++) {
        samples[j] = sound_signal_at(&amplitude, j) *
            (sound_signal_at(&a, j) + sound_signal_at(&b, j) + sound_signal_at(&c, j));
    }
}

static void sound_output(const SoundStep* step, float* samples) {
    const SoundSignal sound = sound_input(step, zox_id(PinSound), 0);
    for (uint j = 0; j < step->length; j++) {
        samples[j] = sound_signal_at(&sound, j);
    }
}

// one node's signal; 0 if it isn't a sound node
static byte sound_step(const SoundStep* step, float* samples) {
    ecs* world = step->run->world;
    const entity node = step->run->step->node;
    if (zox_has(node, OscillatorNode)) {
        sound_sine(step, zox_id(PinHarmonic), step->frequency, samples);
    } else if (zox_has(node, WobbleNode)) {
        sound_sine(step, zox_id(PinHertz), 1, samples);
    } else if (zox_has(node, SawNode)) {
        sound_edged(step, 0, samples);
    } else if (zox_has(node, PulseNode)) {
        sound_edged(step, 1, samples);
    } else if (zox_has(node, SoundNoiseNode)) {
        sound_noise_samples(step, samples);
    } else if (zox_has(node, EnvelopeNode)) {
        sound_envelope(step, samples);
    } else if (zox_has(node, LowPassNode)) {
        sound_filter(step, 0, samples);
    } else if (zox_has(node, BandPassNode)) {
        sound_filter(step, 1, samples);
    } else if (zox_has(node, SoundMixNode)) {
        sound_mix(step, samples);
    } else if (zox_has(node, SoundOutputNode)) {
        sound_output(step, samples);
    } else {
        return 0;
    }
    return 1;
}
