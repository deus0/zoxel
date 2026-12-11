#ifdef zox_sdl

zoxc(SdlJoystick, SDL_Joystick*);

void free_sdl_gamepad(SdlJoystick *ptr) {
    if (ptr->value) {
        zox_sdl_joystick_close(ptr->value);
    }
}

// closes its handle when removed or its entity deleted (zoxd_dest)
void on_destroyed_SdlJoystick(iter* it) {
    zox_sys_begin();
    zox_sys_out(SdlJoystick);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SdlJoystick, ptr);
        free_sdl_gamepad(ptr);
        ptr->value = 0;
    }
}

#endif
