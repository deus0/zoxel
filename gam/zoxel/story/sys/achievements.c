void achievement_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateAchievements), counter);
        // TODO: This.
        // zox_logv("At [%f] Realm [achievements] [%i] spawned.", zox_current_time, achievements->length);
    }
    zox_sys_on_end();
} zoxd_system(achievement_realm_spawn_system);

// a realm starts generating (core Generating): its achievements are work to do
void realm_achievements_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateAchievements));
}
