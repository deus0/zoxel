// NOTE: A sword used (Activate, its press): its user's swing starts, a cut (bones/dat/swings.c zox_swing_cut: raised by
//  the head, down across, the blade kept in view); only its animation, no hit of its own yet
void item_swing_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, activate);
        if (activate->value != zox_dirty_active) {
            continue;
        }
        const entity user = zox_get_parent(world, e);
        if (zox_valid(user) && !zox_has(user, Dead)) {
            skeleton_swing_begin(world, user, e, zox_current_time, zox_getv(e, SwingTime), zox_swing_cut, float3_zero);
        }
    }
    zox_sys_on_end();
} zoxd_system(item_swing_system);
