#define ui_hold_click_delay 0.45f

static entity hold_progress_bar(ecs* world, entity element) {
    return zox_get_child_by_id(world, element, zox_id(HoldProgress));
}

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
        const float progress = clampf(held->value / ui_hold_click_delay, 0, 1);
        const entity bar = hold_progress_bar(world, e);
        if (zox_valid(bar)) {
            zox_setv(bar, BarLevel, clampf(held->value / ui_hold_click_delay, 0, 1));
            zox_setv(bar, Layer, (zox_has(e, Layer) ? zox_getv(e, Layer) : 0) + 1);
            const int2 element_size = zox_has(e, LayoutSize) ? zox_getv(e, LayoutSize) : int2_single(64);
            int2 size = zox_getv(bar, LayoutSize);
            const int width = (int) floorf(element_size.x * clampf(held->value / ui_hold_click_delay, 0, 1));
            zox_set_tag(bar, Invisible, width == 0);
            if (size.x != width) {
                size.x = width;
                zox_setv(bar, LayoutSize, size);
                zox_setv(bar, LayoutPosition, ((int2) { -(element_size.x - width) / 2, 0 }));
                zox_add(bar, LayoutSizeDirty);
            }
        }
        if (held->value < ui_hold_click_delay) {
            continue;
        }
        zox_add(e, HoldCompleted);
        zox_remove(e, Holding);
        on_element_clicked(world, clicker->value, e);
    }
    zox_sys_on_end();
} zoxd_system(hold_click_system);
