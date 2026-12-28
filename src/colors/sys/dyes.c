// a realm's dyes, what its cloth is coloured with (doc/design/shops.md), of its theme (engine's src/colors/ins/dye.c), each
//  named by its seed as its ores are
void realm_dyes_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        generate_step_end(world, e, zox_id(GenerateDyes), counter);
        entity dyes[5];
        const byte count = spawn_dyes(world, e, dyes);
        for (byte r = 0; r < count; r++) {
            char name[32];
            generate_name((uint) seed_of(seed->value, "dye", r), name);
            set_ZoxName(world, dyes[r], name);
        }
    }
    zox_sys_on_end();
} zoxd_system(realm_dyes_spawn_system);

// a realm starts generating (core Generating): its dyes are work to do
void realm_dyes_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateDyes));
}
