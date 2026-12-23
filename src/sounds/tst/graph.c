// tst: sound_graph_organ, the organ's base sound made by its graph (ins/graph.c) is its function's (organ_sound)
//  - an organ spawned alone, its base sound made by instrument_graph_system from the shared graph
//  - every sample the function's at the base's pitch
//  - a second of it at notes 27, 45 and 63: its pitch within 2% and its level within a quarter of the old note's
//  - the graph unchanged by its run
//  - run: bash bsh/tst.sh sound_graph_organ
static entity zox_tst_organ;
static char* zox_tst_organ_graph_text;

byte zox_tst_sound_graph_organ_ready(ecs* world) {
    if (!zox_tst_organ) {
        zox_tst_organ_graph_text = zox_tst_graph_text(world, sound_graph_organ, "graph_before.txt");
        zox_tst_organ = spawn_instrument(world, zox_new(), instrument_organ, 0);
        return 0;
    }
    zox_tst_waiting = "the organ's base sound";
    return instrument_base_sound(world, zox_tst_organ) != 0;
}

void zox_tst_sound_graph_organ_check(ecs* world) {
    const entity sound = zox_get_child_by_id(world, zox_tst_organ, zox_id(Sound));
    zox_tst_check(zox_get_link(world, sound, NodeGraphLink) == sound_graph_organ, "the organ's base sound has no graph");
    const SoundData* base = instrument_base_sound(world, zox_tst_organ);
    float* old = malloc(sound_sample_rate * sizeof(float));
    float* made = malloc(sound_sample_rate * sizeof(float));
    zox_tst_check(sound_graph_samples(world, sound_graph_organ, instrument_base_frequency(instrument_organ), made,
        base->length), "the graph didn't run");
    instrument_base_samples(instrument_organ, instrument_base_frequency(instrument_organ), old, base->length);
    float differ = 0, unmade = 0;
    for (uint j = 0; j < base->length; j++) {
        differ = fmaxf(differ, fabsf(base->value[j] - old[j]));
        unmade = fmaxf(unmade, fabsf(base->value[j] - made[j]));
    }
    zox_log("[tst] the base sound is at most [%g] from its function's", differ);
    zox_tst_check(differ < 0.0001f, "the base sound is up to [%.4f] from its function's", differ);
    zox_tst_check(unmade == 0, "the base sound isn't its graph's, up to [%.4f] from it", unmade);
    static const byte notes[] = { 27, 45, 63 };
    for (int n = 0; n < 3; n++) {
        const float frequency = note_frequencies[notes[n]];
        generate_instrument_samples(instrument_organ, frequency, 1, 0.5f, 0, old, sound_sample_rate);
        zox_tst_note_played(world, instrument_base_entity(world, zox_tst_organ), instrument_organ, frequency, 1, 0.5f, made, sound_sample_rate);
        const double level = zox_tst_rms(made, sound_sample_rate) / zox_tst_rms(old, sound_sample_rate);
        const float pitch_old = zox_tst_instrument_pitch(old, sound_sample_rate, frequency);
        const float pitch = zox_tst_instrument_pitch(made, sound_sample_rate, frequency);
        zox_log("[tst] note [%i] at [%.1fhz], its old one at [%.1fhz], [%.3f]x as loud", notes[n], pitch, pitch_old, level);
        zox_tst_check(fabs(level - 1) < zox_tst_level_tolerance, "note [%i] is [%.2f]x as loud as its old one", notes[n], level);
        zox_tst_check(pitch_old > 0 && fabsf(pitch - pitch_old) / pitch_old < 0.02f,
            "note [%i] sounds at [%.1fhz], its old one at [%.1fhz]", notes[n], pitch, pitch_old);
    }
    zox_tst_graph_unchanged(world, sound_graph_organ, zox_tst_organ_graph_text);
    free(made);
    free(old);
}

void zox_tsts_sound_graphs() {
    zox_tst_add("sound_graph_organ", zox_tst_sound_graph_organ_ready, zox_tst_sound_graph_organ_check, 30);
    zox_tst_set_setup("sound_graph_organ", NULL, 1);
}
