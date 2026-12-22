// tst: sound_trigger, a sound generated plays: GenerateSound, then its Dirty triggers it (sound_play_event, an observer)
//  that mixes it (SoundPlaying) (the core Dirty: a non fragmenting event, removed once its observers ran)
//  - the mixer runs without an audio device (tests run --background), so the test turns sounds and audio on;
//    it waits for the generated-sound prefab and the playing sound, not a wall-clock delay
//  - run: bash bsh/tst.sh sound_trigger
int zox_tst_sound_trigger_frames = 0;
entity zox_tst_sound_trigger_sound = 0;
int zox_tst_sound_trigger_voices = 0;

byte zox_tst_sound_trigger_ready(ecs* world) {
    zox_tst_progress(++zox_tst_sound_trigger_frames);
    nosounds = 0;
    audio_enabled = 1;
    if (!zox_tst_sound_trigger_sound) {
        if (!zox_valid(prefab_sound_generated)) {
            zox_tst_waiting = "the generated sound prefab";
            return 0;
        }
        zox_tst_stop_sounds(world);
        zox_tst_sound_trigger_sound = spawn_sound_generated(world, prefab_sound_generated, instrument_piano, 440, 2, 0.5f);
        zox_tst_sound_trigger_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the sound in the mixer";
    zox_tst_sound_trigger_voices = zox_tst_sounds_playing(world);
    return zox_tst_sound_trigger_voices > 0 || zox_tst_sound_trigger_frames > 120;
}

void zox_tst_sound_trigger_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_sound_trigger_sound, "no sound spawned");
    zox_tst_check(zox_tst_sound_trigger_voices > 0, "the mixer plays nothing [%i]", zox_tst_sound_trigger_voices);
}

void zox_tsts_sound_trigger() {
    zox_tst_add("sound_trigger", zox_tst_sound_trigger_ready, zox_tst_sound_trigger_check, 30);
    zox_tst_set_setup("sound_trigger", NULL, 1);
}
