// tst: sound_distance, how loud a sound is at a distance (fun/spatial.c)
//  - full volume within sound_min_distance, silent at and past sound_max_distance
//  - at twice the min distance it is half: sound_min_distance / distance
//  - over 200 steps from 0 past sound_max_distance it never gets louder than the step before
//  - run: bash bsh/tst.sh sound_distance
static void zox_tst_sound_distance_check(ecs* world) {
    (void) world;
    zox_tst_check(sound_distance_gain(0) == 1, "at distance 0 the gain is [%.3f], not 1", sound_distance_gain(0));
    zox_tst_check(sound_distance_gain(sound_min_distance) == 1, "at sound_min_distance the gain is [%.3f], not 1", sound_distance_gain(sound_min_distance));
    zox_tst_check(sound_distance_gain(sound_max_distance) == 0, "at sound_max_distance the gain is [%.3f], not 0", sound_distance_gain(sound_max_distance));
    zox_tst_check(sound_distance_gain(sound_max_distance + 1) == 0, "past sound_max_distance the gain is [%.3f], not 0", sound_distance_gain(sound_max_distance + 1));
    const float half = sound_distance_gain(2 * sound_min_distance);
    zox_tst_check(fabsf(half - 0.5f) < 0.001f, "at twice the min distance the gain is [%.3f], not 0.5", half);
    const float end = sound_max_distance + 1;
    float last = 1000;
    int louder = 0;
    for (int i = 0; i <= 200; i++) {
        const float gain = sound_distance_gain(end * i / 200);
        louder += gain > last + 0.0001f;
        last = gain;
    }
    zox_tst_check(louder == 0, "the gain got louder over [%i] steps", louder);
}
