#ifdef zox_sdl

zoxc(SdlGameController, zox_sdl_gamepad*);

// closes its handle when removed or its entity deleted (zoxd_dest)
void on_destroyed_SdlGameController(iter* it) {
    zox_sys_begin();
    zox_sys_out(SdlGameController);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SdlGameController, ptr);
        if (ptr->value) {
            zox_sdl_gamepad_close(ptr->value);
        }
        ptr->value = 0;
    }
}

#endif
