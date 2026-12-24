// a player's action by its tag, 0 if it has none
entity get_input_action(ecs* world, entity player, entity action) {
    const entity actions = zox_get_child_by_id(world, player, zox_id(InputActions));
    return actions ? zox_get_child_by_id(world, actions, action) : 0;
}

// a button action's state (devices_get_pressed and the rest read it as any button's)
byte get_input_button(ecs* world, entity player, entity action) {
    const entity e = get_input_action(world, player, action);
    return e ? zox_getv(e, ZeviceButton) : 0;
}

// whose action it is
static inline entity get_input_action_player(ecs* world, entity action) {
    return zox_get_parent(world, zox_get_parent(world, action));
}

// what a source gives this frame: a button's state, or a stick's push
typedef struct {
    entity device;
    entity zevice;      // the component it's read from
    byte type;
    byte button;
    float2 push;
} input_source;

static byte input_binding_takes(ecs* world, entity e, const input_source* source) {
    return zox_has(e, InputBinding) && zox_getv(e, DeviceButtonType) == source->type &&
        zox_get_link(world, e, ZeviceLink) == source->zevice &&
        zox_has_id(source->device, zox_get_link(world, e, DeviceLink)) &&
        (!zox_has(e, InputBindingLocked) || zox_getv(source->device, MouseLock));
}

static void input_binding_press(ecs* world, entity actions, entity e, const input_source* source) {
    const entity action = zox_get_child_by_id(world, actions, zox_get_link(world, e, InputActionLink));
    if (!action) {
        return;
    }
    ZeviceButton* button = zox_has(action, ZeviceButton) ? zox_getm(action, ZeviceButton) : NULL;
    ZeviceStick* stick = zox_has(action, ZeviceStick) ? zox_getm(action, ZeviceStick) : NULL;
    if (button) {
        // the sources' states together, none of its own: a map switched with a key held isn't a press
        button->value |= source->button;
        if (devices_get_pressed(button->value)) {
            devices_set_released_this_frame(&button->value, 0);
        }
    }
    const float2 push = zox_has(e, ZeviceStick) ? zox_getv(e, ZeviceStick) : source->push;
    if (stick && button && devices_get_pressed_this_frame(source->button)) {
        stick->value = push;
    } else if (stick && !button && (source->zevice == zox_id(ZeviceStick) || devices_get_pressed(source->button))) {
        stick->value = float2_add(stick->value, push);
    }
}

// whether a map binds a source, its actions pressed by it (press)
//  - a map with a DeviceLink takes all of that device's, bound or not (a text field the keyboard)
static byte input_map_takes(ecs* world, entity map, const input_source* source, entity actions, byte press) {
    const entity device = zox_get_link(world, map, DeviceLink);
    byte takes = device && zox_has_id(source->device, device);
    iter it = zox_children(world, map);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (input_binding_takes(world, it.entities[i], source)) {
                takes = 1;
                if (press) {
                    input_binding_press(world, actions, it.entities[i], source);
                }
            }
        }
    }
    return takes;
}

static void input_source_add(ecs* world, entity actions, const input_source source) {
    if (!source.button && !source.push.x && !source.push.y) {
        return;
    }
    entity taking = 0;
    int highest = -1;
    zox_each_link(world, actions, InputMapLinks, map) {
        const int priority = zox_has(map, InputMapPriority) ? zox_getv(map, InputMapPriority) : 0;
        if (priority > highest && input_map_takes(world, map, &source, actions, 0)) {
            taking = map;
            highest = priority;
        }
    }
    if (taking) {
        input_map_takes(world, taking, &source, actions, 1);
    }
}

// a player's actions from its devices, as they are now
void fill_input_actions(ecs* world, entity actions) {
    iter it = zox_children(world, actions);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, ZeviceButton)) {
                zox_setm(e, ZeviceButton, 0);
            }
            if (zox_has(e, ZeviceStick)) {
                zox_setm(e, ZeviceStick, float2_zero);
            }
        }
    }
    const entity player = zox_get_parent(world, actions);
    entity devices[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, player, devices, zox_children_capacity, zox_id(Device));
    for (uint i = 0; i < count; i++) {
        const entity device = devices[i];
        if (zox_has(device, Disabled)) {
            continue;
        }
        iter it2 = zox_children(world, device);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                const entity e = it2.entities[j];
                if (zox_has(e, Disabled) || !zox_has(e, Zevice)) {
                    continue;
                }
                input_source source = { .device = device, .type = zox_getv(e, DeviceButtonType) };
                #define zox_input_button(T) \
                    if (zox_has(e, T)) { \
                        source.zevice = zox_id(T); \
                        source.button = zox_getv(e, T); \
                        input_source_add(world, actions, source); \
                    }
                zox_input_button(ZeviceButton)
                zox_input_button(ZevicePointer)
                zox_input_button(ZevicePointerRight)
                #undef zox_input_button
                source.button = 0;
                if (zox_has(e, ZeviceStick)) {
                    source.zevice = zox_id(ZeviceStick);
                    source.push = zox_getv(e, ZeviceStick);
                    input_source_add(world, actions, source);
                }
                if (zox_has(e, ZeviceWheel) && zox_getv(e, ZeviceWheel).y) {
                    // a notch is a press of its way, for the frame
                    source.zevice = zox_id(ZeviceWheel);
                    source.type = zox_getv(e, ZeviceWheel).y > 0 ? zox_wheel_up : zox_wheel_down;
                    source.button = process_input_button(0, 1);
                    source.push = float2_zero;
                    input_source_add(world, actions, source);
                }
            }
        }
    }
    // a press to observe, as a key's: KeyDown, with the action's own tag
    it = zox_children(world, actions);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, ZeviceButton) && devices_get_pressed_this_frame(zox_getv(e, ZeviceButton))) {
                zox_add(e, KeyDown);
            }
        }
    }
}
