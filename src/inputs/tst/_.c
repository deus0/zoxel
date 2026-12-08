#include "keyboard.c"

void zox_tsts_inputs(ecs* world) {
    zox_on_add(zox_tst_keyboard_down_event, [none] inputs.KeyDown);
    zox_on_add(zox_tst_keyboard_up_event, [none] inputs.KeyUp);
    zox_tst_add("keyboard_events", zox_tst_keyboard_events_ready, zox_tst_keyboard_events_check, 10);
}
