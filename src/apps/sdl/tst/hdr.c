// tst: sdl_hdr_events, monitor movement and display/hdr transitions refresh the window's HDR state
static byte zox_tst_sdl_hdr_events_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_sdl_hdr_events_check(ecs* world) {
    (void) world;
    const SDL_EventType types[] = {
        SDL_EVENT_WINDOW_MOVED,
        SDL_EVENT_WINDOW_DISPLAY_CHANGED,
        SDL_EVENT_WINDOW_HDR_STATE_CHANGED,
        SDL_EVENT_WINDOW_SHOWN,
    };
    for (byte i = 0; i < sizeof(types) / sizeof(*types); i++) {
        SDL_Event event = { .type = types[i] };
        zox_tst_check(sdl_event_window_hdr_changed(&event), "window event [%i] doesn't refresh HDR detection", types[i]);
    }
    SDL_Event event = { .type = SDL_EVENT_WINDOW_RESIZED };
    zox_tst_check(!sdl_event_window_hdr_changed(&event), "an unrelated resize counts as an HDR transition");
}

void zox_tsts_sdl_hdr() {
    zox_tst_add("sdl_hdr_events", zox_tst_sdl_hdr_events_ready, zox_tst_sdl_hdr_events_check, 10);
    zox_tst_set_setup("sdl_hdr_events", NULL, 1);
}
