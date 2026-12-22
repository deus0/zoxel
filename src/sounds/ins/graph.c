// sound graphs (doc/plans/sounds.md): an instrument's base sound made by nodes, shared by every realm's instruments and
//  never written: each run by its stack (sys/graph.c), all at once
//  - every node makes a signal, a number a sample; an input holds one number, or is wired to a graph variable or to
//    another node's "sound" output
//  - nodes run in their chain's order, a node after those it reads; the last one's signal is the sound
entity sound_graph_organ;

entity spawn_sound_graph(ecs* world, const char* name) {
    const entity graph = spawn_nodegraph(world, 0, name);
    zox_add(graph, SoundGraph);
    zox_add(graph, NodeGraphStacked);
    zox_add(graph, GraphStack);
    return graph;
}

// the graph's next node (tag, name its editor label), after last (0: its first), with its "sound" output
static entity sound_graph_node(ecs* world, entity graph, entity* last, entity tag, const char* name) {
    const entity e = spawn_node_leaf(world, prefab_node);
    zox_add_id(e, tag);
    set_ZoxName(world, e, name);
    spawn_node_output(world, e, zox_id(PinSound));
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

// a sine at harmonic times the base's pitch, its phase in radians
static entity sound_graph_oscillator(ecs* world, entity graph, entity* last, float harmonic, float amplitude, float phase) {
    const entity e = sound_graph_node(world, graph, last, zox_id(OscillatorNode), "oscillator");
    sound_node_float(world, e, zox_id(PinHarmonic), harmonic);
    sound_node_float(world, e, zox_id(PinAmplitude), amplitude);
    sound_node_float(world, e, zox_id(PinPhase), phase);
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
    return graph;
}

void spawn_sound_graphs(ecs* world) {
    sound_graph_organ = spawn_sound_graph_organ(world);
}
