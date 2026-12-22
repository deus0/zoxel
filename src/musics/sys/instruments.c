// A realm's instruments, spawned at its music step (sounds' spawn_instruments), its children: the realm's music and
//  effects are made from their base sounds while it plays (sound_instruments)
void instruments_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateRealm);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateRealm, state);
        if (state->value != zox_generate_realm_music) {
            continue;
        }
        sound_instruments = spawn_instruments(world, e);
    }
    zox_sys_on_end();
} zoxd_system(instruments_realm_spawn_system);
