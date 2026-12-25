// the key that calls them (F, the pad's up): all in if any's out, else out as many as can be; why none came, it says
void spawn_actions_pals(ecs* world) {
    add_input_action(world, zox_id(ActionPals), 1, 0);
    bind_key(world, zox_id(MapGameplay), zox_id(ActionPals), zox_key_f);
    bind_button(world, zox_id(MapGameplay), zox_id(ActionPals), zox_btn_dpad_up);
}

// a reply to a call that brought none out or in
static const char* pals_none_came(ecs* world, entity owner) {
    entity_array_d* pals = pals_collect(world, owner);
    const char* why = pals->size ? pal_summon_refusal(world, owner, pals->data[0]) : "You have no pals yet";
    dispose_entity_array_d(pals);
    return why ? why : "No room for it here";
}

void pals_call_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity player = get_input_action_player(world, e);
        if (!devices_get_pressed_this_frame(button->value) || !zox_valid(player)) {
            continue;
        }
        const entity character = pal_owner_character(world, player);
        if (character && !pals_call(world, player)) {
            zoxball_words(world, pals_none_came(world, player), zoxball_burst_color,
                float3_add(zoxball_hand(world, character), float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, 1 })));
        }
    }
    zox_sys_on_end();
} zoxd_system(pals_call_system);
