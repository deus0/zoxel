int joysticks_count;
int joystick_axes;
int last_axis_index;
int last_clicked_index = 0;

#ifdef zox_sdl

void initialize_sdl_gamepads(ecs *world, entity app) {
    byte dbg_log = 0;
    // SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    joysticks_count = zox_num_gamepads();
    if (joysticks_count == 0) {
        return;
    }
    if (dbg_log) {
        zox_log("Startup Gamepads: [%d]", joysticks_count);
    }
    for (int i = 0; i < joysticks_count; i++) {
        if (using_sdl_gamecontrollers) {
            SDL_JoystickID id = zox_get_gamepad(i);
            if (zox_is_gamepad(id)) {
                zox_sdl_gamepad* controller = zox_sdl_gamepad_open(id);
                if (!controller) {
                    zox_loge("Joystick Error: %s", SDL_GetError());
                    continue;
                }
                if (dbg_log) {
                    zox_log("   - Startup Gamepad [%s]", zox_sdl_gamepad_name(controller));
                }
                spawn_gamepad_sdl_controller(
                    world,
                    app,
                    controller);
            }
        }
    }
}

#else

void initialize_sdl_gamepads(ecs *world, entity app) { }

#endif
