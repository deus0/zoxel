// a player jumps on the ground, swims in water (held, a stroke a frame), as npcs do
void player3d_jump_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        if (!devices_get_pressed(button->value)) {
            continue;
        }
        const entity character = zox_get_link(world, get_input_action_player(world, e), CharacterLink);
        if (!zox_valid(character) || !zox_has(character, Character3) || zox_has(character, DisableMovement) ||
            (!zox_getv(character, CanJump) && !zox_has(character, InWater)))
        {
            continue;
        }
        zox_setv(character, JumpState, jump_state_trigger);
    }
    zox_sys_on_end();
} zoxd_system(player3d_jump_system);
