entity prefab_input_actions;    // a player's actions: every module adds its own as it's imported (add_input_action)

entity spawn_prefab_input_actions(ecs* world) {
    zox_prefab();
    zox_prefab_name("input_actions");
    zox_add(e, InputActions);
    return e;
}

// an action every player has from now on, its kind its tag: a button, or with an axis a stick's push
//  - both (a slot picked by its number): pressed, its stick is the push of what pressed it
entity add_input_action(ecs* world, entity action, byte is_button, byte is_axis) {
    zox_prefab();
    zox_prefab_name("input_action");
    zox_add(e, Zevice);
    zox_add_id(e, action);
    if (is_button) {
        zox_setv(e, ZeviceButton, 0);
    }
    if (is_axis) {
        zox_setv(e, ZeviceStick, float2_zero);
    }
    zox_set_parent_non_fragment(world, e, prefab_input_actions);
    return e;
}
