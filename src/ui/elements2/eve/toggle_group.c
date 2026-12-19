// a toggle group's toggle clicked (its ActiveStateDirty, non fragmenting): its panel shown or hidden
void toggle_group_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ActiveState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ActiveState, state);
        toggle_group_show(world, e, state->value);
    }
}
