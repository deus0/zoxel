// sound graphs (doc/plans/sounds.md): an instrument's base sound made by nodes, shared by every realm's instruments and
//  never written: each run by its stack (sys/graph.c), all at once
//  - every node makes a signal, a number a sample; an input holds one number, or is wired to a graph variable or to
//    another node's "sound" output
//  - nodes run in their chain's order, a node after those it reads; its output node, the last, has the sound
entity spawn_sound_preview(ecs* world, entity graph, entity holder, lint seed);
entity sound_graph_organ;

entity spawn_sound_graph(ecs* world, const char* name) {
    const entity graph = spawn_nodegraph(world, 0, name);
    zox_add(graph, SoundGraph);
    zox_add(graph, NodeGraphStacked);
    zox_add(graph, GraphStack);
    return graph;
}

// a number a realm could set, its default
static entity sound_graph_variable(ecs* world, entity graph, const char* name, float value) {
    const entity e = spawn_node_variable(world, graph, name);
    zox_setv(e, FloatValue, value);
    return e;
}

static entity spawn_sound_graph_step(ecs* world, entity tag, const char* name) {
    const entity e = spawn_node_leaf(world, prefab_node);
    zox_add_id(e, tag);
    set_ZoxName(world, e, name);
    if (tag != zox_id(SoundOutputNode)) {
        spawn_node_output(world, e, zox_id(PinSound));
    }
    return e;
}

// the graph's next node (tag, name its editor label), after last (0: its first), with its "sound" output
//  - last NULL: in no graph yet, as the editor's create menu makes them (graph and last below too)
static entity sound_graph_node(ecs* world, entity graph, entity* last, entity tag, const char* name) {
    const entity e = spawn_sound_graph_step(world, tag, name);
    if (last) {
        new_link_single_node(world, *last ? *last : graph, e);
        *last = e;
    }
    return e;
}

// a node's input holding its own value
static void sound_node_float(ecs* world, entity node, entity role, float value) {
    const entity e = spawn_node_input(world, node, role, 0, 0);
    zox_setv(e, FloatValue, value);
}

// a node's input wired to another node's sound, 0: left as it is
static void sound_node_wire(ecs* world, entity node, entity role, entity source) {
    if (source) {
        wire_node_input(world, node, role, find_node_pin(world, source, zox_id(NodeOutput), zox_id(PinSound)));
    }
}

// a tone: a kind of wave (tag) at harmonic times the base's pitch, its phase in radians
static entity sound_graph_tone(ecs* world, entity graph, entity* last, entity tag, const char* name, float harmonic,
    float amplitude, float phase)
{
    const entity e = sound_graph_node(world, graph, last, tag, name);
    sound_node_float(world, e, zox_id(PinHarmonic), harmonic);
    sound_node_float(world, e, zox_id(PinAmplitude), amplitude);
    sound_node_float(world, e, zox_id(PinPhase), phase);
    return e;
}

// a sine
entity sound_graph_oscillator(ecs* world, entity graph, entity* last, float harmonic, float amplitude, float phase) {
    return sound_graph_tone(world, graph, last, zox_id(OscillatorNode), "oscillator", harmonic, amplitude, phase);
}

entity sound_graph_saw(ecs* world, entity graph, entity* last, float harmonic, float amplitude, float phase) {
    return sound_graph_tone(world, graph, last, zox_id(SawNode), "saw", harmonic, amplitude, phase);
}

// high for width of its cycle
entity sound_graph_pulse(ecs* world, entity graph, entity* last, float harmonic, float amplitude, float phase, float width) {
    const entity e = sound_graph_tone(world, graph, last, zox_id(PulseNode), "pulse", harmonic, amplitude, phase);
    sound_node_float(world, e, zox_id(PinPulseWidth), width);
    return e;
}

entity sound_graph_noise(ecs* world, entity graph, entity* last, float amplitude, float seed) {
    const entity e = sound_graph_node(world, graph, last, zox_id(SoundNoiseNode), "noise");
    sound_node_float(world, e, zox_id(PinAmplitude), amplitude);
    sound_node_float(world, e, zox_id(PinSeed), seed);
    return e;
}

// from easing to to: 63% of the way in seconds, 95% in three times that, after delay seconds
entity sound_graph_envelope(ecs* world, entity graph, entity* last, float from, float to, float seconds, float delay) {
    const entity e = sound_graph_node(world, graph, last, zox_id(EnvelopeNode), "envelope");
    sound_node_float(world, e, zox_id(PinFrom), from);
    sound_node_float(world, e, zox_id(PinTo), to);
    sound_node_float(world, e, zox_id(PinTime), seconds);
    sound_node_float(world, e, zox_id(PinDelay), delay);
    return e;
}

// a filter (tag its kind) of sound, its cutoff in times the base's pitch
static entity sound_graph_filter(ecs* world, entity graph, entity* last, entity tag, const char* name, entity sound,
    float cutoff, float resonance)
{
    const entity e = sound_graph_node(world, graph, last, tag, name);
    sound_node_float(world, e, zox_id(PinSound), 0);
    sound_node_float(world, e, zox_id(PinCutoff), cutoff);
    sound_node_float(world, e, zox_id(PinResonance), resonance);
    sound_node_wire(world, e, zox_id(PinSound), sound);
    return e;
}

entity sound_graph_low_pass(ecs* world, entity graph, entity* last, entity sound, float cutoff, float resonance) {
    return sound_graph_filter(world, graph, last, zox_id(LowPassNode), "low pass", sound, cutoff, resonance);
}

entity sound_graph_band_pass(ecs* world, entity graph, entity* last, entity sound, float cutoff, float resonance) {
    return sound_graph_filter(world, graph, last, zox_id(BandPassNode), "band pass", sound, cutoff, resonance);
}

// a slow sine, in hertz
entity sound_graph_wobble(ecs* world, entity graph, entity* last, float hertz, float amplitude, float phase) {
    const entity e = sound_graph_node(world, graph, last, zox_id(WobbleNode), "wobble");
    sound_node_float(world, e, zox_id(PinHertz), hertz);
    sound_node_float(world, e, zox_id(PinAmplitude), amplitude);
    sound_node_float(world, e, zox_id(PinPhase), phase);
    return e;
}

// two sounds (0: none) and a number summed, times amplitude
entity sound_graph_mix(ecs* world, entity graph, entity* last, entity a, entity b, float c, float amplitude) {
    const entity e = sound_graph_node(world, graph, last, zox_id(SoundMixNode), "mix");
    sound_node_float(world, e, zox_id(PinA), 0);
    sound_node_float(world, e, zox_id(PinB), 0);
    sound_node_float(world, e, zox_id(PinC), c);
    sound_node_float(world, e, zox_id(PinAmplitude), amplitude);
    sound_node_wire(world, e, zox_id(PinA), a);
    sound_node_wire(world, e, zox_id(PinB), b);
    return e;
}

// its sound: another node's
entity sound_graph_output(ecs* world, entity graph, entity* last, entity source) {
    const entity e = sound_graph_node(world, graph, last, zox_id(SoundOutputNode), "output");
    spawn_node_input(world, e, zox_id(PinSound), 0, 0);
    sound_node_wire(world, e, zox_id(PinSound), source);
    return e;
}

// the editor's create menu's
static entity spawn_oscillator_default(ecs* world) {
    return sound_graph_oscillator(world, 0, NULL, 1, 0.8f, 0);
}

static entity spawn_saw_default(ecs* world) {
    return sound_graph_saw(world, 0, NULL, 1, 0.8f, 0);
}

static entity spawn_pulse_default(ecs* world) {
    return sound_graph_pulse(world, 0, NULL, 1, 0.8f, 0, 0.5f);
}

static entity spawn_noise_default(ecs* world) {
    return sound_graph_noise(world, 0, NULL, 0.8f, 0);
}

static entity spawn_envelope_default(ecs* world) {
    return sound_graph_envelope(world, 0, NULL, 1, 0, 0.3f, 0);
}

static entity spawn_low_pass_default(ecs* world) {
    return sound_graph_low_pass(world, 0, NULL, 0, 4, 1);
}

static entity spawn_band_pass_default(ecs* world) {
    return sound_graph_band_pass(world, 0, NULL, 0, 1, 4);
}

static entity spawn_wobble_default(ecs* world) {
    return sound_graph_wobble(world, 0, NULL, 5, 0.1f, 0);
}

static entity spawn_sound_mix_default(ecs* world) {
    return sound_graph_mix(world, 0, NULL, 0, 0, 0, 1);
}

static entity spawn_sound_output_default(ecs* world) {
    return sound_graph_output(world, 0, NULL, 0);
}

// organ_sound (bop/organ.c): three sines mixed, bending the phase of a fourth an octave up
//  - "brightness": how far they bend it, its overtones
entity spawn_sound_graph_organ(ecs* world) {
    const entity graph = spawn_sound_graph(world, "sound_organ");
    const entity brightness = sound_graph_variable(world, graph, "brightness", 1);
    entity last = 0;
    const entity a = sound_graph_oscillator(world, graph, &last, 1, 1, 0);
    const entity b = sound_graph_oscillator(world, graph, &last, 1, 0.5f, 0.25f);
    const entity c = sound_graph_oscillator(world, graph, &last, 1, 0.25f, 0.5f);
    const entity mix = sound_graph_mix(world, graph, &last, a, b, 0, 1);
    sound_node_wire(world, mix, zox_id(PinC), c);
    wire_node_input(world, mix, zox_id(PinAmplitude), brightness);
    const entity carrier = sound_graph_oscillator(world, graph, &last, 2, 0.94f, 0);
    sound_node_wire(world, carrier, zox_id(PinPhase), mix);
    sound_graph_output(world, graph, &last, carrier);
    return graph;
}

void spawn_sound_graphs(ecs* world) {
    add_node_preview(spawn_sound_preview);
    add_graph_node_kind("oscillator", zox_id(SoundGraph), spawn_oscillator_default);
    add_graph_node_kind("saw", zox_id(SoundGraph), spawn_saw_default);
    add_graph_node_kind("pulse", zox_id(SoundGraph), spawn_pulse_default);
    add_graph_node_kind("noise", zox_id(SoundGraph), spawn_noise_default);
    add_graph_node_kind("wobble", zox_id(SoundGraph), spawn_wobble_default);
    add_graph_node_kind("envelope", zox_id(SoundGraph), spawn_envelope_default);
    add_graph_node_kind("low pass", zox_id(SoundGraph), spawn_low_pass_default);
    add_graph_node_kind("band pass", zox_id(SoundGraph), spawn_band_pass_default);
    add_graph_node_kind("mix", zox_id(SoundGraph), spawn_sound_mix_default);
    add_graph_node_kind("output", zox_id(SoundGraph), spawn_sound_output_default);
}
