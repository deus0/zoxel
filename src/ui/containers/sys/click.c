void data_ui_click_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_getv(e, ClickEvent)) {
            continue;
        }
        const entity mouse = get_player_data_mouse(world, zox_getv(e, Clicker));
        if (zox_valid(mouse)) {
            data_ui_click_transfer(world, mouse, e);
        }
    }
}
