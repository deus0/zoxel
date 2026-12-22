// a player's actions, the global map on
entity spawn_input_actions(ecs* world, entity player) {
    zox_instance(prefab_input_actions);
    zox_name("input_actions");
    zox_set_parent(world, e, player);
    zox_link(world, e, InputMapLinks, zox_id(MapGlobal));
    return e;
}

// a map of a player's on or off, by its tag: as its state changes, a text field takes the keyboard
void set_input_map(ecs* world, entity player, entity map, byte is_on) {
    const entity actions = zox_get_child_by_id(world, player, zox_id(InputActions));
    if (!actions) {
        return;
    }
    if (is_on) {
        zox_link(world, actions, InputMapLinks, map);
    } else {
        zox_unlink(world, actions, InputMapLinks, map);
    }
}

// a map that takes all of a device's inputs, bound or not, from the maps under it (a text field's keyboard)
void take_input_device(ecs* world, entity map, entity device, byte priority) {
    zox_setv(map, InputMapPriority, priority);
    zox_link(world, map, DeviceLink, device);
}

// a source bound to an action in a map, all by their tags: a device (Keyboard), its zevice's component (ZeviceButton)
//  and type (zox_key_space)
//  - more on the binding it returns: ZeviceStick (a button's push of an axis), InputBindingLocked
entity bind_input(ecs* world, entity map, entity action, entity device, entity zevice, byte type) {
    const entity e = zox_new();
    zox_add(e, InputBinding);
    zox_setv(e, DeviceButtonType, type);
    zox_set_parent(world, e, map);
    zox_link(world, e, InputActionLink, action);
    zox_link(world, e, DeviceLink, device);
    zox_link(world, e, ZeviceLink, zevice);
    return e;
}

entity bind_key(ecs* world, entity map, entity action, byte key) {
    return bind_input(world, map, action, zox_id(Keyboard), zox_id(ZeviceButton), key);
}

entity bind_button(ecs* world, entity map, entity action, byte button) {
    return bind_input(world, map, action, zox_id(Gamepad), zox_id(ZeviceButton), button);
}

void bind_key_axis(ecs* world, entity map, entity action, byte key, float2 push) {
    const entity e = bind_key(world, map, action, key);
    zox_setv(e, ZeviceStick, push);
}
