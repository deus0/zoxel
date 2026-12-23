// the synths' graphs (bop/synths.c), their sounds the same: a realm's base sounds are made by these, the main menu (no
//  realm) plays the functions
//  - "brightness": where the filter's cutoff starts or ends, in times the note's pitch (glass: how far its strike bends it)

// a pad: three saws a little apart, its filter opening as it swells, breathing with a slow wobble
//  - "detune_up" and "detune_down": the outer saws' pitch
entity spawn_sound_graph_synth_pad(ecs* world) {
    const entity graph = spawn_sound_graph(world, "sound_synth_pad");
    const entity brightness = sound_graph_variable(world, graph, "brightness", 4.7f);
    const entity detune_up = sound_graph_variable(world, graph, "detune_up", 1.0059f);
    const entity detune_down = sound_graph_variable(world, graph, "detune_down", 0.9943f);
    entity last = 0;
    const entity saw = sound_graph_saw(world, graph, &last, 1, 1, 0);
    const entity above = sound_graph_saw(world, graph, &last, 1, 1, 2 * M_PI * 0.33);
    wire_node_input(world, above, zox_id(PinHarmonic), detune_up);
    const entity below = sound_graph_saw(world, graph, &last, 1, 1, 2 * M_PI * 0.67);
    wire_node_input(world, below, zox_id(PinHarmonic), detune_down);
    const entity saws = sound_graph_mix(world, graph, &last, saw, above, 0, 1);
    sound_node_wire(world, saws, zox_id(PinC), below);
    const entity swell = sound_graph_envelope(world, graph, &last, 1.2f, 0, 0.9f, 0);
    wire_node_input(world, swell, zox_id(PinTo), brightness);
    const entity breath = sound_graph_wobble(world, graph, &last, 0.35f, 0.15f, 0);
    const entity cutoff = sound_graph_mix(world, graph, &last, swell, breath, 0, 1);
    const entity filter = sound_graph_low_pass(world, graph, &last, saws, 1, 1.1f);
    sound_node_wire(world, filter, zox_id(PinCutoff), cutoff);
    const entity air = sound_graph_noise(world, graph, &last, 0.01f, 0);
    const entity mix = sound_graph_mix(world, graph, &last, filter, air, 0, 1);
    sound_graph_output(world, graph, &last, mix);
    return graph;
}

// glass: a sine bent by one an octave up, hard as it's struck then a pure ring, a faint shimmer above
entity spawn_sound_graph_synth_glass(ecs* world) {
    const entity graph = spawn_sound_graph(world, "sound_synth_glass");
    const entity brightness = sound_graph_variable(world, graph, "brightness", 2.45f);
    entity last = 0;
    const entity strike = sound_graph_envelope(world, graph, &last, 0, 0.25f, 1 / 7.0f, 0);
    wire_node_input(world, strike, zox_id(PinFrom), brightness);
    const entity octave = sound_graph_oscillator(world, graph, &last, 2, 0, 0);
    sound_node_wire(world, octave, zox_id(PinAmplitude), strike);
    const entity shimmer = sound_graph_oscillator(world, graph, &last, 3.51f, 0.08f, 0);
    const entity bend = sound_graph_mix(world, graph, &last, octave, shimmer, 0, 1);
    const entity ring = sound_graph_envelope(world, graph, &last, 1, 0, 1 / 2.4f, 0);
    const entity tone = sound_graph_oscillator(world, graph, &last, 1, 0, 0);
    sound_node_wire(world, tone, zox_id(PinAmplitude), ring);
    sound_node_wire(world, tone, zox_id(PinPhase), bend);
    sound_graph_output(world, graph, &last, tone);
    return graph;
}

// a bass: a saw and a sine under it, its filter plucked open then closing to a dark hum
entity spawn_sound_graph_synth_bass(ecs* world) {
    const entity graph = spawn_sound_graph(world, "sound_synth_bass");
    const entity brightness = sound_graph_variable(world, graph, "brightness", 11.5f);
    entity last = 0;
    const entity saw = sound_graph_saw(world, graph, &last, 1, 1, 0);
    const entity pluck = sound_graph_envelope(world, graph, &last, 0, 2.5f, 1 / 7.0f, 0);
    wire_node_input(world, pluck, zox_id(PinFrom), brightness);
    const entity filter = sound_graph_low_pass(world, graph, &last, saw, 1, 1.6f);
    sound_node_wire(world, filter, zox_id(PinCutoff), pluck);
    const entity sine = sound_graph_oscillator(world, graph, &last, 1, 0.6f, 0);
    const entity fall = sound_graph_envelope(world, graph, &last, 1, 0.75f, 1 / 3.0f, 0);
    const entity mix = sound_graph_mix(world, graph, &last, filter, sine, 0, 1);
    sound_node_wire(world, mix, zox_id(PinAmplitude), fall);
    sound_graph_output(world, graph, &last, mix);
    return graph;
}

// a lead: a hollow pulse, its width slowly moving, scooping up into its note, a vibrato fading in, a sine an octave up
//  - its vibrato eases in along a curve, the function's is a straight line
entity spawn_sound_graph_synth_lead(ecs* world) {
    const entity graph = spawn_sound_graph(world, "sound_synth_lead");
    const entity brightness = sound_graph_variable(world, graph, "brightness", 6);
    const entity vibrato = sound_graph_variable(world, graph, "vibrato", 0.006f);
    entity last = 0;
    const entity fade = sound_graph_envelope(world, graph, &last, 0, 0, 0.2f, 0.25f);
    wire_node_input(world, fade, zox_id(PinTo), vibrato);
    const entity wobble = sound_graph_wobble(world, graph, &last, 5.3f, 0, 0);
    sound_node_wire(world, wobble, zox_id(PinAmplitude), fade);
    const entity scoop = sound_graph_envelope(world, graph, &last, 0.985f, 1, 0.04f, 0);
    const entity pitch = sound_graph_mix(world, graph, &last, wobble, 0, 1, 1);
    sound_node_wire(world, pitch, zox_id(PinAmplitude), scoop);
    const entity sway = sound_graph_wobble(world, graph, &last, 0.6f, 0.18f, 0);
    const entity width = sound_graph_mix(world, graph, &last, sway, 0, 0.5f, 1);
    const entity pulse = sound_graph_pulse(world, graph, &last, 1, 1, 0, 0.5f);
    sound_node_wire(world, pulse, zox_id(PinHarmonic), pitch);
    sound_node_wire(world, pulse, zox_id(PinPulseWidth), width);
    const entity octave_pitch = sound_graph_mix(world, graph, &last, pitch, 0, 0, 2);
    const entity octave = sound_graph_oscillator(world, graph, &last, 1, 0.25f, 0);
    sound_node_wire(world, octave, zox_id(PinHarmonic), octave_pitch);
    const entity mix = sound_graph_mix(world, graph, &last, pulse, octave, 0, 1);
    const entity cutoff = sound_graph_envelope(world, graph, &last, 0, 3, 0.25f, 0);
    wire_node_input(world, cutoff, zox_id(PinFrom), brightness);
    const entity filter = sound_graph_low_pass(world, graph, &last, mix, 1, 0.9f);
    sound_node_wire(world, filter, zox_id(PinCutoff), cutoff);
    sound_graph_output(world, graph, &last, filter);
    return graph;
}

// wind: noise whistling through a narrow band at its note, the band drifting
//  - "whistle": how narrow, a clearer note the higher
entity spawn_sound_graph_synth_wind(ecs* world) {
    const entity graph = spawn_sound_graph(world, "sound_synth_wind");
    const entity whistle = sound_graph_variable(world, graph, "whistle", 7);
    entity last = 0;
    const entity noise = sound_graph_noise(world, graph, &last, 1, 0);
    const entity slow = sound_graph_wobble(world, graph, &last, 0.23f, 0.12f, 0);
    const entity quick = sound_graph_wobble(world, graph, &last, 0.61f, 0.05f, 0);
    const entity drift = sound_graph_mix(world, graph, &last, slow, quick, 1, 1);
    const entity filter = sound_graph_band_pass(world, graph, &last, noise, 1, 1);
    sound_node_wire(world, filter, zox_id(PinCutoff), drift);
    wire_node_input(world, filter, zox_id(PinResonance), whistle);
    sound_graph_output(world, graph, &last, filter);
    return graph;
}
