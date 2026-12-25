void button_event_jump(ecs *world, ClickEventData event) {
    entity player = event.clicker;
    entity character = zox_get_link(world, player, CharacterLink);
    if (zox_valid(character) && zox_has(character, CanJump) && zox_getv(character, CanJump)) {
        zox_setv(character, JumpState, 1);
    }
}

void button_event_attack(ecs *world, ClickEventData event) {
    entity player = event.clicker;
    entity character = zox_get_link(world, player, CharacterLink);
    if (zox_valid(character) && zox_has(character, TriggerActionA)) {
        zox_setv(character, TriggerActionA, 1);
    }
    // pressed as a mouse's or a gamepad's is
    const entity action = get_input_action(world, player, zox_id(ActionPrimary));
    if (action) {
        zox_add(action, KeyDown);
    }
}

void button_event_speak(ecs *world, ClickEventData event) {
    entity player = event.clicker;
    entity character = zox_get_link(world, player, CharacterLink);
    if (zox_valid(character) && zox_has(character, TriggerActionB)) {
        zox_setv(character, TriggerActionB, 1);
    }
}
