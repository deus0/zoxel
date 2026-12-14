// the focused input field takes the keyboard's typing (zox_text_typed, cleared here), backspace, and enter or escape
// to unfocus or submit an opted-in field; the keys pressed are taken (keyboard_take_keys)
void input_field_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    if (input_field_focus && !zox_valid(input_field_focus)) {
        input_field_focus = 0;
        zox_text_input_wanted = 0;
    }
    for (int i = 0; i < it->count && input_field_focus; i++) {
        zox_sys_e();
        const byte submits = zox_has(input_field_focus, TextInputSubmit);
        const byte quote = keyboard_key_pressed(world, e, zox_key_back_quote);
        const byte backspace = keyboard_key_pressed(world, e, zox_key_backspace);
        const byte escape = keyboard_key_pressed(world, e, zox_key_escape);
        const byte enter = keyboard_key_pressed(world, e, zox_key_enter);
        // its keys are the field's: no game shortcut after it sees them (Enter or Escape pausing, a digit's action)
        keyboard_take_keys(world, e);
        if (submits && quote) {
            // a submitting field's backquote is its panel's: it closes the terminal (player_terminal_system)
            devices_set_pressed_this_frame(&zox_getm(keyboard_get_key(world, e, zox_key_back_quote), ZeviceButton)->value, 1);
        }
        if (!submits || !quote) {
            input_field_type(world, zox_text_typed);
        }
        zox_text_typed[0] = 0;
        if (backspace) {
            input_field_backspace(world);
        }
        if (escape) {
            input_field_unfocus(world);
        } else if (enter && submits) {
            zox_add(input_field_focus, TextInputSubmitted);
        } else if (enter) {
            input_field_unfocus(world);
        }
    }
    // taken, or typed with nothing focused
    zox_text_typed[0] = 0;
    zox_sys_on_end();
} zoxd_system(input_field_system);
