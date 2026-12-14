byte using_sdl_gamecontrollers = 1;
int2 static_mouse_wheel;
#include "wrp/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "dbg/_.c"

void reset_sdl_inputs() {
    static_mouse_wheel = int2_zero;
}

void dispose_sdl_inputs(ecs* world, void* ctx) {
    close_sdl_input();
}

void import_sdl_inputs(ecs* world) {
    zox_module(sdl_inputs);
    zox_module_dispose(dispose_sdl_inputs);
    zox_components_sdl_inputs(world);
    spawn_prefabs_sdl_input(world);
    zox_systems_sdl_inputs(world);
    // the platform's keyboard (android's IME) shown while a field is edited, a physical keyboard's too (it types as
    //  well: android hides its IME for one by default)
    SDL_SetHint(SDL_HINT_ENABLE_SCREEN_KEYBOARD, "1");
    initialize_sdl_input();
}

