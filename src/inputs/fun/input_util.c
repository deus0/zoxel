// #define zox_debug_zevice_states

// A right finger that didn't begin on UI turns the view by its pixel delta when the virtual look stick is off.
byte touch_look_swiping(ecs* world, entity e) {
    (void) world;
    if (touch_look_joystick || !zox_has(e, Finger) || zox_has(e, TouchLookBlocked) || zox_has(e, Disabled) ||
        zox_getv(e, DeviceButtonType) != zox_device_stick_right ||
        !zox_has(e, ZevicePointer) || !zevice_pointer_has_input(zox_get(e, ZevicePointer)))
    {
        return 0;
    }
    return 1;
}

// this disables any buttons (zevices) of a device, until they are released, then they get auto re enabled
void disable_inputs_until_release(
    ecs *world,
    entity player)
{
    if (!zox_valid(player)) {
        return;
    }
    entity devices[zox_children_capacity];
    uint length = zox_get_children_by_id(
        world,
        player,
        devices,
        zox_children_capacity,
        zox_id(Device));
    for (uint j = 0; j < length; j++) {
        entity e2 = devices[j];
        if (!zox_valid(e2)) {
            continue;
        }
        if (!zox_has(e2, Gamepad)) {
            continue;
        }
        uint children_capacity = zox_children_capacity;
        entity children[children_capacity];
        uint children_length = zox_get_children(
            world,
            e2,
            children,
            children_capacity);
        for (uint i = 0; i < children_length; i++) {
            entity e3 = children[i];
            if (zox_has(e3, Disabled)) {
                continue;
            }
            byte has_input = 0;
            if (zox_has(e3, ZeviceStick)) {
                const ZeviceStick* stick = zox_get(e3, ZeviceStick);
                has_input = zevice_stick_has_input(
                    stick,
                    joystick_min_cutoff);
            } else if (zox_has(e3, ZeviceButton)) {
                const ZeviceButton* button = zox_get(e3, ZeviceButton);
                has_input = button->value !=  0;
            }
            if (has_input) {
                zox_add(e3, Disabled);
                zox_logv("  = button disabled [%lu] at %f",
                    e3,
                    zox_current_time);
            }
        }
    }
}
