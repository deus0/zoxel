// tst: button_click_state, get_button_click_state (fun/click_state.c) turns a pressed flag and the previous state
//  into the new state's flags (dat/button_flags.c)
//  - from 0, pressed: is pressed and pressed this frame, not released
//  - pressing a state that only has is_pressed keeps that state
//  - letting go of that state: not pressed, released this frame
//  - from 0, not pressed: 0
//  - run: bash bsh/tst.sh button_click_state
static byte zox_tst_button_click_state_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_button_click_state_check(ecs* world) {
    (void) world;
    byte pressed = get_button_click_state(0, 1);
    zox_tst_check(devices_get_pressed(pressed) && devices_get_pressed_this_frame(pressed) &&
        !devices_get_released_this_frame(pressed),
        "a press from 0 gave pressed [%i] pressed this frame [%i] released [%i]",
        devices_get_pressed(pressed), devices_get_pressed_this_frame(pressed),
        devices_get_released_this_frame(pressed));
    byte held = 0;
    devices_set_is_pressed(&held, 1);
    byte held_again = get_button_click_state(held, 1);
    zox_tst_check(held_again == held && devices_get_pressed(held_again) && !devices_get_pressed_this_frame(held_again) &&
        !devices_get_released_this_frame(held_again),
        "pressing a held button changed its state to [%i]", held_again);
    byte let_go = get_button_click_state(held, 0);
    zox_tst_check(!devices_get_pressed(let_go) && devices_get_released_this_frame(let_go),
        "letting go gave pressed [%i] released this frame [%i]",
        devices_get_pressed(let_go), devices_get_released_this_frame(let_go));
    zox_tst_check(get_button_click_state(0, 0) == 0, "no press from 0 gave [%i]", get_button_click_state(0, 0));
}
