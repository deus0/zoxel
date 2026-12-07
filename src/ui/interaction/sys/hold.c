#define ui_hold_click_delay 0.45f

void hold_click_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Clicker);
    zox_sys_out(HoldTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Clicker, clicker);
        zox_sys_o(HoldTime, held);
        held->value += zox_delta_time;
        if (held->value < ui_hold_click_delay) {
            continue;
        }
        zox_remove(e, Holding);
        on_element_clicked(world, clicker->value, e);
    }
    zox_sys_on_end();
} zoxd_system(hold_click_system);
