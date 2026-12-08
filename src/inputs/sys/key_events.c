void key_down_reset_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, KeyDown);
    }
    zox_sys_on_end();
} zoxd_system(key_down_reset_system);

void key_up_reset_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, KeyUp);
    }
    zox_sys_on_end();
} zoxd_system(key_up_reset_system);
