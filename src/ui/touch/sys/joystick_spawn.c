// a finger's joystick spawned where it pressed (SpawnVirtualJoystick), on the main thread
void virtual_joystick_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZevicePointerPosition);
    zox_sys_in(DeviceButtonType);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, SpawnVirtualJoystick);
        zox_sys_i(ZevicePointerPosition, position);
        zox_sys_i(DeviceButtonType, button_type);
        entity joystick = zox_get_link(world, e, VirtualZeviceLink);
        entity device = zox_get_link(world, e, DeviceLink);
        entity player = zox_valid(device) ? zox_get_parent(world, device) : 0;
        entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
        if (!zox_valid(joystick) || !zox_valid(canvas)) {
            continue;
        }
        // its joystick's ui (spawn_virtual_joystick links it to the virtual joystick, not the finger)
        entity joystick_ui = zox_get_link(world, joystick, ElementLink);
        if (zox_valid(joystick_ui)) {
            continue;
        }
        spawn_virtual_joystick(world, canvas, position->value, e, joystick, button_type->value);
    }
    zox_sys_on_end();
} zoxd_system(virtual_joystick_spawn_system);