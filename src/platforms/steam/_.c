#include "com/_.c"
#include "fun/game_store.c"
#include "eve/_.c"
#include "io/test_steam_io.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void module_dispose_steam(ecs* world, void* ctx) {
    (void) ctx;
    dispose_game_store(world);
}

void import_steam(ecs* world) {
    zox_module(steam);
    zox_module_dispose(module_dispose_steam);
    zox_components_steam(world);
    zox_steam_events(world);
#ifdef zox_tests
    zox_tsts_steam();
#endif
}
