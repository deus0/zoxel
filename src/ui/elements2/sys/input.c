// the focused input field takes the keyboard's typing (zox_text_typed, cleared here), backspace, and enter or escape
// to unfocus or submit an opted-in field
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
        if (!submits || !keyboard_key_pressed(world, e, zox_key_back_quote)) {
            input_field_type(world, zox_text_typed);
        }
        zox_text_typed[0] = 0;
        if (keyboard_key_pressed(world, e, zox_key_backspace)) {
            input_field_backspace(world);
        }
        if (keyboard_key_pressed(world, e, zox_key_escape)) {
            input_field_unfocus(world);
        } else if (keyboard_key_pressed(world, e, zox_key_enter) && submits) {
            zox_add(input_field_focus, TextInputSubmitted);
        } else if (keyboard_key_pressed(world, e, zox_key_enter)) {
            input_field_unfocus(world);
        }
    }
    // taken, or typed with nothing focused
    zox_text_typed[0] = 0;
    zox_sys_on_end();
} zoxd_system(input_field_system);
