// tst: sound_graph_nodes, each sound node's samples against numbers worked out by hand (sys/graph_nodes.c)
//  - a graph a node, run a second at 441hz: a cycle is 100 samples
//  - saw: a line from -1 to 1 a cycle, its jump smoothed, its phase in radians; pulse: high for its width, centred on 0
//  - noise: the same each run, another by another seed; envelope: 1/e of the way left after its time, waits its delay
//  - low and band pass: a sine under, at and over their cutoff; wobble: its hertz whatever the base's pitch
//  - a pitch easing from 1 to 2 turns as many cycles as it adds up to (multiplied by the time it'd be 13% more)
//  - run: bash bsh/tst.sh sound_graph_nodes
#define zox_tst_nodes_frequency 441.0f
enum { tst_saw, tst_saw_half, tst_pulse, tst_noise, tst_noise_seed, tst_envelope, tst_low_under, tst_low_over, tst_band_at,
    tst_band_over, tst_wobble, tst_sweep, tst_sweep_saw, tst_nodes_end };
static entity zox_tst_node_graphs[tst_nodes_end];

static entity zox_tst_node_graph(ecs* world, int kind) {
    const entity graph = spawn_sound_graph(world, "tst_sound_node");
    entity last = 0;
    // what the kinds that read another node read
    entity from = 0;
    if (kind == tst_low_under || kind == tst_low_over || kind == tst_band_at || kind == tst_band_over) {
        from = sound_graph_oscillator(world, graph, &last, kind == tst_low_over || kind == tst_band_over ? 8 : 1, 1, 0);
    } else if (kind == tst_sweep || kind == tst_sweep_saw) {
        from = sound_graph_envelope(world, graph, &last, 1, 2, 0.25f, 0);
    }
    entity node = 0;
    switch (kind) {
        case tst_saw: node = sound_graph_saw(world, graph, &last, 1, 1, 0); break;
        case tst_saw_half: node = sound_graph_saw(world, graph, &last, 1, 1, M_PI); break;
        case tst_pulse: node = sound_graph_pulse(world, graph, &last, 1, 1, 0, 0.25f); break;
        case tst_noise: node = sound_graph_noise(world, graph, &last, 1, 0); break;
        case tst_noise_seed: node = sound_graph_noise(world, graph, &last, 1, 1); break;
        case tst_envelope: node = sound_graph_envelope(world, graph, &last, 3, 1, 0.1f, 0.2f); break;
        case tst_low_under: node = sound_graph_low_pass(world, graph, &last, from, 8, 0.7f); break;
        case tst_low_over: node = sound_graph_low_pass(world, graph, &last, from, 1, 0.7f); break;
        case tst_band_at:
        case tst_band_over: node = sound_graph_band_pass(world, graph, &last, from, 1, 4); break;
        case tst_wobble: node = sound_graph_wobble(world, graph, &last, 5, 0.3f, 0); break;
        case tst_sweep: node = sound_graph_oscillator(world, graph, &last, 1, 1, 0); break;
        case tst_sweep_saw: node = sound_graph_saw(world, graph, &last, 1, 1, 0); break;
    }
    if (kind == tst_sweep || kind == tst_sweep_saw) {
        sound_node_wire(world, node, zox_id(PinHarmonic), from);
    }
    sound_graph_output(world, graph, &last, node);
    return graph;
}

byte zox_tst_sound_graph_nodes_ready(ecs* world) {
    if (!zox_tst_node_graphs[0]) {
        for (int i = 0; i < tst_nodes_end; i++) {
            zox_tst_node_graphs[i] = zox_tst_node_graph(world, i);
        }
        return 0;
    }
    return 1;
}

static void zox_tst_node_samples(ecs* world, int kind, float frequency, float* samples) {
    graph_stack(world, zox_tst_node_graphs[kind]);
    zox_tst_check(sound_graph_samples(world, zox_tst_node_graphs[kind], frequency, samples, sound_sample_rate),
        "graph [%i] didn't run", kind);
}

static void zox_tst_sample(const char* name, const float* samples, uint j, float expected) {
    zox_tst_check(fabsf(samples[j] - expected) < 0.001f, "[%s] sample [%u] is [%.4f], not [%.4f]", name, j, samples[j], expected);
}

// times it goes up past 0
static int zox_tst_cycles(const float* samples) {
    int cycles = 0;
    for (int j = 1; j < sound_sample_rate; j++) {
        cycles += samples[j - 1] <= 0 && samples[j] > 0;
    }
    return cycles;
}

void zox_tst_sound_graph_nodes_check(ecs* world) {
    float* a = malloc(sound_sample_rate * sizeof(float));
    float* b = malloc(sound_sample_rate * sizeof(float));
    const float hz = zox_tst_nodes_frequency;
    zox_tst_node_samples(world, tst_saw, hz, a);
    zox_tst_sample("saw", a, 25, -0.5f);
    zox_tst_sample("saw", a, 75, 0.5f);
    zox_tst_sample("saw", a, 100 * 300 + 25, -0.5f);
    zox_tst_node_samples(world, tst_saw_half, hz, a);
    zox_tst_sample("saw half a cycle on", a, 25, 0.5f);
    zox_tst_node_samples(world, tst_pulse, hz, a);
    zox_tst_sample("pulse", a, 10, 1.5f);
    zox_tst_sample("pulse", a, 60, -0.5f);
    zox_tst_sample("pulse", a, 100 * 300 + 10, 1.5f);

    zox_tst_node_samples(world, tst_noise, hz, a);
    zox_tst_node_samples(world, tst_noise, hz, b);
    zox_tst_check(!memcmp(a, b, sound_sample_rate * sizeof(float)), "the same noise differs when made again");
    zox_tst_check(fabs(zox_tst_rms(a, sound_sample_rate) - 0.577) < 0.02, "noise is [%.3f] loud, not even from -1 to 1",
        zox_tst_rms(a, sound_sample_rate));
    zox_tst_node_samples(world, tst_noise_seed, hz, b);
    double alike = 0;
    for (int j = 0; j < sound_sample_rate; j++) {
        alike += a[j] * b[j] / sound_sample_rate;
    }
    zox_tst_check(fabs(alike) < 0.02, "another seed's noise is alike by [%.3f]", alike);

    zox_tst_node_samples(world, tst_envelope, hz, a);
    zox_tst_sample("envelope", a, 0, 3);
    zox_tst_sample("envelope", a, 8820, 3);
    zox_tst_sample("envelope", a, 8820 + 4410, 1 + 2 * expf(-1));

    // the second half, once they've settled; a sine is 0.707 loud
    const uint half = sound_sample_rate / 2;
    double loud[4];
    for (int i = 0; i < 4; i++) {
        zox_tst_node_samples(world, tst_low_under + i, hz, a);
        loud[i] = zox_tst_rms(a + half, half) / sqrt(0.5);
    }
    zox_log("[tst] low pass under its cutoff [%.3f], over [%.3f], band pass at its cutoff [%.3f], over [%.3f]", loud[0],
        loud[1], loud[2], loud[3]);
    zox_tst_check(fabs(loud[0] - 1) < 0.02, "a low pass 3 octaves over a sine plays it [%.3f] as loud", loud[0]);
    zox_tst_check(loud[1] < 1.1 / 64, "a low pass 3 octaves under a sine plays it [%.3f] as loud, not 1/64", loud[1]);
    zox_tst_check(fabs(loud[2] - 4) < 0.05, "a band pass of 4 at a sine plays it [%.3f] as loud, not 4", loud[2]);
    zox_tst_check(loud[3] < 0.15, "a band pass 3 octaves under a sine plays it [%.3f] as loud, not 1/8", loud[3]);

    zox_tst_node_samples(world, tst_wobble, hz, a);
    zox_tst_node_samples(world, tst_wobble, hz * 2, b);
    zox_tst_sample("wobble", a, 2205, 0.3f);
    zox_tst_check(!memcmp(a, b, sound_sample_rate * sizeof(float)), "a wobble changes with the base's pitch");

    // 1 to 2 over 0.25: its sum over a second is 2 - 0.25 * (1 - e^-4)
    const int cycles = (int) (hz * (2 - 0.25 * (1 - exp(-4))));
    for (int kind = tst_sweep; kind <= tst_sweep_saw; kind++) {
        zox_tst_node_samples(world, kind, hz, a);
        const int turned = zox_tst_cycles(a);
        zox_tst_check(abs(turned - cycles) <= 1, "a moving pitch turns [%i] cycles, not [%i]", turned, cycles);
    }
    free(a);
    free(b);
}

void zox_tsts_sound_graph_nodes() {
    zox_tst_add("sound_graph_nodes", zox_tst_sound_graph_nodes_ready, zox_tst_sound_graph_nodes_check, 30);
    zox_tst_set_setup("sound_graph_nodes", NULL, 1);
}
