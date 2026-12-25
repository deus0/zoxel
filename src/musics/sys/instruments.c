// A realm's instruments, spawned as it generates (GenerateInstruments, sounds' spawn_instruments), its children: the
//  realm's music and effects are made from their base sounds while it plays (sound_instruments)
void instruments_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateInstruments), counter);
        if (!zox_disable_instruments) {
            sound_instruments = spawn_instruments(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(instruments_realm_spawn_system);

// a realm starts generating (core Generating): its instruments are work to do
void realm_instruments_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateInstruments));
}
