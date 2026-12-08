extern void hide_virtual_keyboard(SDL_Window*);

// NOTE: Used on FLX1S because phosh keeps putting it there!
void hide_virtual_keyboard_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(SDLWindow);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(SDLWindow, window);
        if (is_virtual_keyboard_shown(window->value)) {
            // zox_logw("Virtual Keyboard shown");
            hide_virtual_keyboard(window->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(hide_virtual_keyboard_system);

void toggle_virtual_keyboard_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (!zox_valid(main_app) || !zox_has(main_app, SDLWindow)) {
        return;
    }
    const SDLWindow* window = zox_get(main_app, SDLWindow);
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (keyboard_key_down(world, e, zox_key_left_control) && keyboard_key_pressed(world, e, zox_key_t)) {
            zox_log("Toggling Virtual Keyboard");
            toggle_virtual_keyboard(window->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(toggle_virtual_keyboard_system);