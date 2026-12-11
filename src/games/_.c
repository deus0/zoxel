/*
 * +------------------------------------------------------------------+
 * | Zox Module: Games                                                   |
 * |                                                                  |
 * |  Sessions - Modes - Rules - Worlds - Game State                    |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - Games sits above Players
 *      - Handles Game Orchestration
 *      - Spawns Terrain and Player Characters
 *
 *  TODO:
 *
 *      - Remove GameStateTarget and just set directly
 *
 * */
#ifdef zox_tests
#include "tst/level.c"
#endif
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/state.c"
#endif
#include "games2/_.c"
#include "games2/_.c"
#ifndef zox_disable_net
    #include "net/_.c"
#endif

static void process_launch_games(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "games"), argv)) {
            process_arguments_games(world, argv, 3);
        }
    }
}

void import_games(ecs* world) {
    zox_module(games);
    zox_launch_help("Game",
        "        --freeroam          free camera, not attached to the character\n");
#ifdef zox_tests
    zox_on_add(zox_tst_level_boot_event, [none] core.Booted);
    zox_tsts_game_states(world);
#endif
    zox_components_games(world);
    zox_systems_games(world);
    spawn_launch_arg(world, zox_lookup(world, "games"), "--freeroam");
    zox_on_add(process_launch_games, [none] args.ArgInvoke);
    spawn_prefabs_games(world);
#ifndef zox_disable_net
    zox_add_module(gamesnet);
#endif
    // zox_module_dispose(dispose_games);
    // initialize_events_games();
}

