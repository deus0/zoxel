// reset each zevice in a system, on EcsOnLoad
void zevice_button_reset_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_begin();
    zox_sys_out(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ZeviceButton, button);
        if (devices_get_pressed_this_frame(button->value)) {
            devices_set_pressed_this_frame(&button->value, 0);
            if (dbg_log) {
                zox_log("Pressed this frame is resetting [%s]", zox_sys_e_name);
            }
        } else if (devices_get_released_this_frame(button->value))  {
            devices_set_released_this_frame(&button->value, 0);
            if (dbg_log) {
                zox_log("Releasing this frame is resetting [%s]", zox_sys_e_name);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(zevice_button_reset_system);

void zevice_pointer_reset_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(ZevicePointer);
    zox_sys_out(ZevicePointerOld);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ZevicePointer, zevicePointer);
        zox_sys_o(ZevicePointerOld, zevicePointerOld);
        zevicePointerOld->value = zevicePointer->value;
        zevicePointer->value = reset_button_state(zevicePointer->value);
    }
    zox_sys_on_end();
} zoxd_system(zevice_pointer_reset_system);

void zevice_pointer_right_reset_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(ZevicePointerRight);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ZevicePointerRight, click);
        click->value = reset_button_state(click->value);
    }
    zox_sys_on_end();
} zoxd_system(zevice_pointer_right_reset_system);

void zevice_pointer_delta_reset_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(ZevicePointerDelta);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ZevicePointerDelta, zevicePointerDelta);
        zevicePointerDelta->value = int2_zero;
    }
    zox_sys_on_end();
} zoxd_system(zevice_pointer_delta_reset_system);

void zevice_finger_reset_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_on_end();
} zoxd_system(zevice_finger_reset_system);
