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
static entity sound_graph_node(ecs* world, entity graph, entity* last, entity tag, const char* name) {
    const entity e = spawn_sound_graph_step(world, tag, name);
    new_link_single_node(world, *last ? *last : graph, e);
    *last = e;
    return e;
}

// a node's input holding its own value
static void sound_node_float(ecs* world, entity node, entity role, float value) {
    const entity e = spawn_node_input(world, node, role, 0, 0);
    zox_setv(e, FloatValue, value);
}

// a node's input wired to another node's sound
static void sound_node_wire(ecs* world, entity node, entity role, entity source) {
    wire_node_input(world, node, role, find_node_pin(world, source, zox_id(NodeOutput), zox_id(PinSound)));
}

static void sound_oscillator_inputs(ecs* world, entity node, float harmonic, float amplitude, float phase) {
    sound_node_float(world, node, zox_id(PinHarmonic), harmonic);
    sound_node_float(world, node, zox_id(PinAmplitude), amplitude);
    sound_node_float(world, node, zox_id(PinPhase), phase);
}

// a sine at harmonic times the base's pitch, its phase in radians
entity sound_graph_oscillator(ecs* world, entity graph, entity* last, float harmonic, float amplitude, float phase) {
    const entity e = sound_graph_node(world, graph, last, zox_id(OscillatorNode), "oscillator");
    sound_oscillator_inputs(world, e, harmonic, amplitude, phase);
    return e;
}

// its sound: another node's
void sound_graph_output(ecs* world, entity graph, entity* last, entity source) {
    const entity e = sound_graph_node(world, graph, last, zox_id(SoundOutputNode), "output");
    sound_node_wire(world, e, zox_id(PinSound), source);
}

// the editor's create menu's
static entity spawn_oscillator_default(ecs* world) {
    const entity e = spawn_sound_graph_step(world, zox_id(OscillatorNode), "oscillator");
    sound_oscillator_inputs(world, e, 1, 0.8f, 0);
    return e;
}

static entity spawn_sound_mix_default(ecs* world) {
    const entity e = spawn_sound_graph_step(world, zox_id(SoundMixNode), "mix");
    sound_node_float(world, e, zox_id(PinA), 0);
    sound_node_float(world, e, zox_id(PinB), 0);
    sound_node_float(world, e, zox_id(PinC), 0);
    sound_node_float(world, e, zox_id(PinAmplitude), 1);
    return e;
}

static entity spawn_sound_output_default(ecs* world) {
    const entity e = spawn_sound_graph_step(world, zox_id(SoundOutputNode), "output");
    spawn_node_input(world, e, zox_id(PinSound), 0, 0);
    return e;
}

// organ_sound (bop/organ.c): three sines mixed, bending the phase of a fourth an octave up
//  - "brightness": how far they bend it, its overtones
entity spawn_sound_graph_organ(ecs* world) {
    const entity graph = spawn_sound_graph(world, "sound_organ");
    const entity brightness = spawn_node_variable(world, graph, "brightness");
    zox_setv(brightness, FloatValue, 1);
    entity last = 0;
    const entity a = sound_graph_oscillator(world, graph, &last, 1, 1, 0);
    const entity b = sound_graph_oscillator(world, graph, &last, 1, 0.5f, 0.25f);
    const entity c = sound_graph_oscillator(world, graph, &last, 1, 0.25f, 0.5f);
    const entity mix = sound_graph_node(world, graph, &last, zox_id(SoundMixNode), "mix");
    sound_node_wire(world, mix, zox_id(PinA), a);
    sound_node_wire(world, mix, zox_id(PinB), b);
    sound_node_wire(world, mix, zox_id(PinC), c);
    wire_node_input(world, mix, zox_id(PinAmplitude), brightness);
    const entity carrier = sound_graph_node(world, graph, &last, zox_id(OscillatorNode), "oscillator");
    sound_node_float(world, carrier, zox_id(PinHarmonic), 2);
    sound_node_float(world, carrier, zox_id(PinAmplitude), 0.94f);
    sound_node_wire(world, carrier, zox_id(PinPhase), mix);
    sound_graph_output(world, graph, &last, carrier);
    return graph;
}

void spawn_sound_graphs(ecs* world) {
    add_node_preview(spawn_sound_preview);
    add_graph_node_kind("oscillator", zox_id(SoundGraph), spawn_oscillator_default);
    add_graph_node_kind("mix", zox_id(SoundGraph), spawn_sound_mix_default);
    add_graph_node_kind("output", zox_id(SoundGraph), spawn_sound_output_default);
    sound_graph_organ = spawn_sound_graph_organ(world);
}
