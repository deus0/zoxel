// tst: sound_graph_synths, each synth's base sound made by its graph (ins/synth_graphs.c) sounds as its function's
//  - the synths spawned alone, their base sounds made by instrument_graph_system
//  - bass, glass, pad and wind: every sample the function's; lead: its vibrato fades in along another curve, so each
//    half second's pitch and level are compared
//  - no graph written by its run
//  - writes <name>_graph.wav and <name>_c.wav, 3 seconds of its base's note, to listen to (bash bsh/tool.sh wav_check)
//  - tst: perf_sound_graphs, a base sound's cost by its function and by its graph, and what the graph holds as it runs
//  - run: bash bsh/tst.sh sound_graph_synths
#define zox_tst_synths_seconds 3
static const byte zox_tst_synths[] = { instrument_synth_bass, instrument_synth_glass, instrument_synth_pad,
    instrument_synth_lead, instrument_synth_wind };
#define zox_tst_synths_count ((int) (sizeof(zox_tst_synths) / sizeof(zox_tst_synths[0])))
static entity zox_tst_synth_entities[zox_tst_synths_count];
static char* zox_tst_synth_texts[zox_tst_synths_count];

byte zox_tst_sound_graph_synths_ready(ecs* world) {
    if (!zox_tst_synth_entities[0]) {
        const entity holder = zox_new();
        for (int i = 0; i < zox_tst_synths_count; i++) {
            zox_tst_synth_texts[i] = zox_tst_graph_text(world, instrument_graph(world, zox_tst_synths[i]), "graph_before.txt");
            zox_tst_synth_entities[i] = spawn_instrument(world, holder, zox_tst_synths[i], 0);
        }
        return 0;
    }
    zox_tst_waiting = "the synths' base sounds";
    byte made = 1;
    for (int i = 0; i < zox_tst_synths_count; i++) {
        made &= instrument_base_sound(world, zox_tst_synth_entities[i]) != 0;
    }
    return made;
}

// the lead's: half a second at a time
static void zox_tst_synth_alike(const char* name, const float* made, const float* old, uint length, float frequency) {
    const uint window = sound_sample_rate / 2;
    double level_worst = 1;
    float pitch_worst = 0;
    for (uint j = 0; j + window <= length; j += window) {
        const double level = zox_tst_rms(made + j, window) / zox_tst_rms(old + j, window);
        const float pitch_old = zox_tst_instrument_pitch(old + j, window, frequency);
        const float differ = fabsf(zox_tst_instrument_pitch(made + j, window, frequency) - pitch_old) / pitch_old;
        level_worst = fabs(level - 1) > fabs(level_worst - 1) ? level : level_worst;
        pitch_worst = fmaxf(pitch_worst, differ);
    }
    zox_log("[tst] [%s] at most [%.3f]x as loud as its function's, its pitch at most [%.3f] percent off", name, level_worst,
        pitch_worst * 100);
    zox_tst_check(fabs(level_worst - 1) < 0.01, "[%s] is [%.3f]x as loud as its function's", name, level_worst);
    zox_tst_check(pitch_worst < 0.001f, "[%s]'s pitch is [%.3f] percent off its function's", name, pitch_worst * 100);
}

void zox_tst_sound_graph_synths_check(ecs* world) {
    const uint length = zox_tst_synths_seconds * sound_sample_rate;     // under each base sound's
    for (int i = 0; i < zox_tst_synths_count; i++) {
        const byte type = zox_tst_synths[i];
        const char* name = instruments[type].name;
        const float frequency = instrument_base_frequency(type);
        const SoundData* base = instrument_base_sound(world, zox_tst_synth_entities[i]);
        float* old = malloc(base->length * sizeof(float));
        const entity graph = instrument_graph(world, type);
        zox_tst_check(zox_get_link(world, zox_get_child_by_id(world, zox_tst_synth_entities[i], zox_id(Sound)), NodeGraphLink)
            == graph && graph, "[%s]'s base sound has no graph", name);
        instrument_base_samples(type, frequency, old, base->length);
        float differ = 0, peak = 0;
        for (uint j = 0; j < base->length; j++) {
            differ = fmaxf(differ, fabsf(base->value[j] - old[j]));
            peak = fmaxf(peak, fabsf(old[j]));
        }
        zox_log("[tst] [%s] a sample at most [%.6f] from its function's, which peaks at [%.2f]", name, differ, peak);
        if (type == instrument_synth_lead) {
            zox_tst_synth_alike(name, base->value, old, base->length, frequency);
        } else {
            zox_tst_check(differ < 0.001f * peak, "[%s]'s base sound is up to [%.4f] from its function's", name, differ);
        }
        zox_tst_graph_unchanged(world, graph, zox_tst_synth_texts[i]);
        // the same note by each
        char file[64];
        generate_instrument_samples(type, frequency, zox_tst_synths_seconds, 0.5f, 0, old, length);
        snprintf(file, sizeof(file), "%s_c.wav", name + strlen("synth_"));
        save_wav(zox_tst_path(file), old, length);
        zox_tst_note_played(world, instrument_base_entity(world, zox_tst_synth_entities[i]), type, frequency,
            zox_tst_synths_seconds, 0.5f, old, length);
        snprintf(file, sizeof(file), "%s_graph.wav", name + strlen("synth_"));
        save_wav(zox_tst_path(file), old, length);
        free(old);
    }
}

// the quickest of a few runs, ms
static double zox_tst_sound_graph_ms(ecs* world, byte type, entity graph, float* samples, uint length) {
    double best = 1e6;
    for (int i = 0; i < 5; i++) {
        const double start = get_time_ms();
        if (graph) {
            sound_graph_samples(world, graph, instrument_base_frequency(type), samples, length);
        } else {
            instrument_base_samples(type, instrument_base_frequency(type), samples, length);
        }
        best = fmin(best, get_time_ms() - start);
    }
    return best;
}

void zox_tst_perf_sound_graphs_check(ecs* world) {
    for (byte type = instrument_none + 1; type < instrument_end; type++) {
        const entity graph = instrument_graph(world, type);
        if (!graph) {
            continue;
        }
        const uint length = instrument_base_length(type);
        float* samples = malloc(length * sizeof(float));
        const byte nodes = graph_stack(world, graph)->count;
        char what[64];
        snprintf(what, sizeof(what), "%s_function", instruments[type].name);
        zox_tst_perf(what, zox_tst_sound_graph_ms(world, type, 0, samples, length), "ms");
        snprintf(what, sizeof(what), "%s_graph", instruments[type].name);
        zox_tst_perf(what, zox_tst_sound_graph_ms(world, type, graph, samples, length), "ms");
        snprintf(what, sizeof(what), "%s_memory", instruments[type].name);
        zox_tst_perf(what, nodes * length * sizeof(float) / (1024.0 * 1024.0), "mb");
        zox_log("[tst] [%s] [%i] nodes, [%.2fs]", instruments[type].name, nodes, length / sample_rate_f);
        free(samples);
    }
}

void zox_tsts_sound_graph_synths() {
    zox_tst_add("sound_graph_synths", zox_tst_sound_graph_synths_ready, zox_tst_sound_graph_synths_check, 30);
    zox_tst_set_setup("sound_graph_synths", NULL, 1);
    zox_tst_add("perf_sound_graphs", zox_tst_sound_instruments_ready, zox_tst_perf_sound_graphs_check, 60);
    zox_tst_set_setup("perf_sound_graphs", NULL, 1);
    zox_tst_set_perf("perf_sound_graphs");
}
