#include "keyboard.c"
#include "actions.c"
#include "click_state.c"

static byte zox_tst_touch_finger_id_ready(ecs* world) {
    return zox_alive(prefab_finger);
}

static void zox_tst_touch_finger_id_check(ecs* world) {
    const entity finger = zox_ins(world, prefab_finger);
    const ulong native_id = UINT64_MAX;
    zox_tst_check(zox_has(finger, TouchFingerID) && zox_getv(finger, TouchFingerID) == 0 &&
        !zox_has(finger, ID), "finger instance did not have its own input identifier");
    zox_setv(finger, TouchFingerID, native_id);
    zox_tst_check(zox_getv(finger, TouchFingerID) == native_id && zox_getv(prefab_finger, TouchFingerID) == 0,
        "finger identifier was truncated or changed its prefab");
    zox_delete(finger);
}

void zox_tsts_inputs(ecs* world) {
    zox_tsts_input_actions(world);
    zox_on_add(zox_tst_keyboard_down_event, [none] inputs.KeyDown);
    zox_on_add(zox_tst_keyboard_up_event, [none] inputs.KeyUp);
    zox_tst_add("keyboard_events", zox_tst_keyboard_events_ready, zox_tst_keyboard_events_check, 10);
    zox_tst_add("button_click_state", zox_tst_button_click_state_ready, zox_tst_button_click_state_check, 10);
    zox_tst_set_setup("button_click_state", NULL, 1);
    zox_tst_add("touch_finger_id", zox_tst_touch_finger_id_ready, zox_tst_touch_finger_id_check, 10);
}
