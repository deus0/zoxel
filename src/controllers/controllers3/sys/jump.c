// a player jumps on the ground, swims in water (held, a stroke a frame), as npcs do
//  - a tap is kept for jump_press_kept: one just before it lands, or as it's still landing, jumped only if the button was
//    held till it could (tst jump_tap)
#define jump_press_kept 0.2     // seconds
void player3d_jump_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity character = zox_get_link(world, get_input_action_player(world, e), CharacterLink);
        if (!zox_valid(character) || !zox_has(character, JumpPressed)) {
            continue;
        }
        JumpPressed* pressed = zox_getm(character, JumpPressed);
        if (devices_get_pressed_this_frame(button->value)) {
            pressed->value = zox_current_time;
        }
        const byte kept = pressed->value && zox_current_time < pressed->value + jump_press_kept;
        if ((!kept && !devices_get_pressed(button->value)) || !zox_has(character, JumpState) || zox_has(character, DisableMovement) ||
            (!zox_getv(character, CanJump) && !zox_has(character, InWater)))
        {
            continue;
        }
        zox_setv(character, JumpState, jump_state_trigger);
        pressed->value = 0;
    }
    zox_sys_on_end();
} zoxd_system(player3d_jump_system);
