// tst: sdl_alt_tab, alt tabbing out of a fullscreen window and back doesn't leave the game frozen
//  - fullscreen minimizes on focus loss: it disposes gpu resources, stops rendering and time
//  - wayland may never send restored, so gaining focus again restores it (apps/sdl/sys/events.c)
//  - pushes real sdl window events (minimized, focus lost, then focus gained) through sdl_events_system
//  - checks: minimized, it stops rendering; focus loss unlocks the mouse; focus back restores rendering, time and only
//    a previously locked mouse's lock (time: enable_time and disable_time are stubs now, timing/set, it never pauses);
//    each stage capped at 120 frames, the checks say what stuck
//  - run: bash bsh/tst.sh sdl_alt_tab
int zox_tst_sat_stage = 0;
int zox_tst_sat_frames = 0;
byte zox_tst_sat_froze = 0, zox_tst_sat_rendering = 0, zox_tst_sat_time = 0;
byte zox_tst_sat_unlocked = 0, zox_tst_sat_relocked = 0;
entity zox_tst_sat_mouse = 0;
entity zox_tst_sat_mouse_free = 0;

void zox_tst_sat_push(ecs* world, Uint32 type) {
    SDL_Window* window = zox_valid(main_app) ? zox_getv(main_app, SDLWindow) : NULL;
    SDL_Event event = { 0 };
    event.type = type;
    event.window.windowID = window ? SDL_GetWindowID(window) : 0;
    SDL_PushEvent(&event);
}

byte zox_tst_sdl_alt_tab_ready(ecs* world) {
    (void) world;
    if (!zox_valid(main_app) || !zox_has(main_app, SDLWindow)) {
        zox_tst_waiting = "the app's window";
        return 0;
    }
    zox_tst_sat_frames++;
    if (zox_tst_sat_stage == 0) {
        // a test's window may start hidden (frozen as minimized): focus in first, it should render
        zox_tst_waiting = "rendering, focused";
        if (zox_tst_sat_frames == 1) {
            zox_tst_sat_push(world, SDL_EVENT_WINDOW_FOCUS_GAINED);
        }
        if (zox_tst_sat_frames < 2 || !rendering) {     // its focus event read, then rendering
            return 0;
        }
        zox_tst_sat_mouse = zox_new();
        zox_add(zox_tst_sat_mouse, MouseLock);
        zox_setv(zox_tst_sat_mouse, MouseLock, 1);
        zox_tst_sat_mouse_free = zox_new();
        zox_setv(zox_tst_sat_mouse_free, MouseLock, 0);
        zox_tst_sat_push(world, SDL_EVENT_WINDOW_FOCUS_LOST);
        zox_tst_sat_push(world, SDL_EVENT_WINDOW_MINIMIZED);
        zox_tst_sat_stage = 1;
        zox_tst_sat_frames = 0;
        return 0;
    }
    if (zox_tst_sat_stage == 1) {
        // frozen and unlocked, or a 120 frame cap for the checks to say which isn't
        zox_tst_waiting = "the minimize";
        zox_tst_sat_froze = !rendering && minimized;
        zox_tst_sat_unlocked = zox_getv(zox_tst_sat_mouse, MouseLock) == 0;
        if ((!zox_tst_sat_froze || !zox_tst_sat_unlocked) && zox_tst_sat_frames < 120) {
            return 0;
        }
        // back in: only focus, no restored (as wayland)
        zox_tst_sat_push(world, SDL_EVENT_WINDOW_FOCUS_GAINED);
        zox_tst_sat_stage = 2;
        zox_tst_sat_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the focus back";
    zox_tst_sat_rendering = rendering && !minimized;
    zox_tst_sat_time = updating_time;
    zox_tst_sat_relocked = zox_getv(zox_tst_sat_mouse, MouseLock) == 1;
    static double trace_at = 0;
    static byte traced = 0;
    if (!trace_at) {
        trace_at = zox_current_time;
    }
    if (!traced && zox_current_time - trace_at > 2) {
        traced = 1;
        SDL_Window* window = zox_getv(main_app, SDLWindow);
        zox_log("[tst] focus wait: rendering [%i] minimized [%i] time [%i] lock [%i] saved [%i] free [%i] flags [%lu]",
            rendering, minimized, updating_time, zox_getv(zox_tst_sat_mouse, MouseLock),
            zox_has(zox_tst_sat_mouse, MouseLockOnFocus), zox_getv(zox_tst_sat_mouse_free, MouseLock),
            (unsigned long) SDL_GetWindowFlags(window));
    }
    return (zox_tst_sat_rendering && zox_tst_sat_time && zox_tst_sat_relocked &&
        !zox_getv(zox_tst_sat_mouse_free, MouseLock)) || zox_tst_sat_frames >= 120;
}

void zox_tst_sdl_alt_tab_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_sat_froze, "minimized, it kept rendering (the test's events didn't arrive?)");
    zox_tst_check(zox_tst_sat_rendering, "focus back (no restored event), it's still not rendering: stuck");
    zox_tst_check(zox_tst_sat_time, "focus back, time is still paused: stuck");
    zox_tst_check(zox_tst_sat_unlocked, "focus loss left the game's mouse locked");
    zox_tst_check(zox_tst_sat_relocked, "focus back didn't restore the mouse's previous lock");
    zox_tst_check(zox_getv(zox_tst_sat_mouse_free, MouseLock) == 0, "focus back locked a mouse that was already free");
}
