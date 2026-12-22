void input_actions_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        fill_input_actions(world, it->entities[i]);
    }
    zox_sys_on_end();
} zoxd_system(input_actions_system);

// after every device's extract, before the readers: registered by the players (their module's between the apps' and the
//  ui's, a phase's systems run in that order)
void zox_systems_input_actions(ecs* world) {
    zox_system_1(input_actions_system, zoxp_inputs_extract, [none] inputs.InputActions);
}
