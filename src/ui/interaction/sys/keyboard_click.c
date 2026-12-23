// Temp system used by keyboard for clicking
// Basically a copy of device_click_system
void keyboard_click_system(iter* it) {
    zox_sys_on_begin();
    if (!keyboard_navigation_mode) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_out(ClickingEntity);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, target);
        zox_sys_o(ClickingEntity, clickee);
        entity player = zox_get_link(world, e, PlayerLink);
        if (!zox_valid(player)) {
            continue;
        }
        entity canvas = zox_get_link(world, player, CanvasLink);
        if (!zox_valid(canvas)) {
            continue;
        }
        byte input_type = 0;
        if (keyboard_key_pressed(world, e, zox_key_enter)) {
            input_type = 1;
        } else if (keyboard_key_released(world, e, zox_key_enter)) {
            input_type = 2;
        }
        if (keyboard_key_pressed(world, e, zox_key_escape) || keyboard_key_pressed(world, e, zox_key_backspace)) {
            zox_log("TODO: Click the close button from here");
        }
        if (!input_type) {
            continue;
        }
        if (input_type == 1) {
            /*if (swindow->value != twindow->value) {
                twindow->value = swindow->value;
                zox_set(canvas, WindowToTop, { twindow->value })
            }*/
            element_press(
                world,
                player,
                &clickee->value,
                target->value,
                zox_drag_mode_none);
        }
        // Released
        else if (input_type == 2) {
            element_release(
                world,
                player,
                &clickee->value,
                target->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(keyboard_click_system);
