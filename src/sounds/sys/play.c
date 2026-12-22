// plays a triggered sound: read and mixed until it has finished (sys/mix.c), with a SoundPosition it plays in 3D
static inline void play_sound(ecs* world, entity e) {
    if (zox_has(e, SoundPlaying) || !zox_valid(mixer_effects)) {
        return;
    }
    // it lives until it has played
    zox_set(e, DestroyInTime, { 0 });
    if (!zox_is_linked_any(world, e, MixerLink)) {
        zox_set_link(world, e, MixerLink, mixer_effects);
    }
    zox_add(e, SoundPlaying);
}

// an observer (on the core Dirty: a sound triggered, its data ready)
void sound_play_event(iter* it) {
    if (mixing_off()) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SoundData);
    zox_sys_in(SoundNote);  // optional
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SoundData, data);
        if (!data->value && !(SoundNote_ && SoundNote_[i].length)) {
            zox_loge("Invalid SoundData, triggered.");
            continue;
        }
        play_sound(world, e);
    }
}

// an observer (on the core Dirty: a sound triggered, its data ready)
void sound_play_ref_event(iter* it) {
    if (mixing_off()) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SoundDataRef);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SoundDataRef, sound);
        if (sound->value) {
            play_sound(world, e);
        }
    }
}
