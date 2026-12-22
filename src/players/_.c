/*
 * +------------------------------------------------------------------+
 * | Zox Module: Players                                              |
 * |                                                                  |
 * |  Profiles - Progress - Identity - Stats - Player State           |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "sta/_.c"
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void players_boot_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity app = it->entities[i];
        on_boot_players(world, app);
        zox_add(app, PlayersReady);
    }
}

void import_players(ecs* world) {
    zox_module(players);
    zox_components_players(world);
    zox_systems_players(world);
    zox_systems_input_actions(world);
    zox_events_players(world);
    zox_on_add(players_boot_event, [none] core.Booted);
    spawn_prefabs_players(world);
    // add_to_event_game_state((zox_game_event) { &game_state_players });
}
