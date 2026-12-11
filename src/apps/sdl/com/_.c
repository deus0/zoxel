zoxc(SDLWindow, SDL_Window*);
zoxc(Renderer, SDL_Renderer*);
zoxc(Context, SDL_GLContext);

// closes its handle when removed or its entity deleted (zoxd_dest)
void on_destroyed_SDLWindow(iter* it) {
    zox_sys_begin();
    zox_sys_out(SDLWindow);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SDLWindow, ptr);
        if (ptr->value != 0) {
            SDL_DestroyWindow(ptr->value);
        }
        ptr->value = 0;
    }
}

// closes its handle when removed or its entity deleted (zoxd_dest)
void on_destroyed_Renderer(iter* it) {
    zox_sys_begin();
    zox_sys_out(Renderer);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Renderer, ptr);
        if (ptr->value != 0) {
            SDL_DestroyRenderer(ptr->value);
        }
        ptr->value = 0;
    }
}

byte zox_app_get_monitor(ecs *world, entity e) {
    if (!zox_valid(e) || !zox_has(e, SDLWindow)) {
        return 0;
    }
    SDL_Window* sdl_window = zox_getv(e, SDLWindow);
    return zox_sdl_get_window_display(sdl_window);
}

// closes its handle when removed or its entity deleted (zoxd_dest)
void on_destroyed_Context(iter* it) {
    zox_sys_begin();
    zox_sys_out(Context);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Context, ptr);
        if (ptr->value != 0) {
            zox_sdl_gl_delete_context(ptr->value);
        }
        ptr->value = 0;
    }
}


void zox_components_sdl(ecs *world) {
    zoxd_dest(SDLWindow);
    zoxd_dest(Context);
    zoxd_dest(Renderer);
}
