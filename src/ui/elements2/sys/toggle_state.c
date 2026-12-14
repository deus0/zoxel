// TODO: Use Entity Colors here instead of globals
/*void toggle_state_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin()
    zox_sys_in(ToggleState);
    zox_sys_in(ToggleStateDirty);
    zox_sys_in(ElementOutlineColor);
    zox_sys_out(OutlineColor);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ToggleState, state);
        zox_sys_i(ToggleStateDirty, dirty);
        zox_sys_i(ElementOutlineColor, idle_outline);
        zox_sys_o(OutlineColor, outline);
        if (dirty->value == zox_dirty_active) {
            // brightness->value = state->value ? ui_active_brightness : ui_default_brightness;
            outline->value = state->value ? style_active(world, zox_id(Button)) : idle_outline->value;
            texture_generate(world, it->entities[i]);
        }
    }
    zox_sys_on_end();
} zoxd_system(toggle_state_system);
*/
