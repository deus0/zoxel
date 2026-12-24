// A character died - a sound of its own, so it doesn't only sound like its last hit
void death_sound_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_sound_effect(world, sound_effect_death, e);
    }
}
