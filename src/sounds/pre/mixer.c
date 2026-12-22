// The mixers: music and effects (voices and ui too), each summing its sounds at its level, and the master that sums
//  those two and that the device plays (sys/mix.c)
entity prefab_mixer;
entity mixer_master;
entity mixer_music;
entity mixer_effects;

entity spawn_prefab_mixer(ecs* world) {
    zox_prefab();
    zox_prefab_name("mixer");
    zox_add(e, Mixer);
    zox_set(e, MixerType, { mixer_type_effects });
    zox_set(e, MixerLevel, { 0 });
    zox_set(e, SoundStretch, { 0 });
    return e;
}

// feeds: the mixer that sums it, 0 for one the device can play
entity spawn_mixer(ecs* world, const char* name, byte type, entity feeds) {
    const entity e = zox_ins(world, prefab_mixer);
    zox_set_unique_name(e, name);
    zox_set(e, MixerType, { type });
    if (feeds) {
        zox_set_link(world, e, MixerLink, feeds);
    } else {
        zox_set(e, MixerOutput, { mixer_stream_new() });
        zox_set(e, MixerMuffle, { 0 });
    }
    return e;
}

void spawn_mixers(ecs* world) {
    mixer_master = spawn_mixer(world, "mixer_master", mixer_type_master, 0);
    mixer_music = spawn_mixer(world, "mixer_music", mixer_type_music, mixer_master);
    mixer_effects = spawn_mixer(world, "mixer_effects", mixer_type_effects, mixer_master);
    mixer_stream_play(zox_get(mixer_master, MixerOutput)->value);
}
