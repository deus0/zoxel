/*
 * +------------------------------------------------------+
 * | Zox Module: Stats                                    |
 * |                                                      |
 * |  Health - Resources - Base Stats - Attributes        |
 * |                                                      |
 * +------------------------------------------------------+
 *
 */
float  combat_regen_mul = 0.25f;
float  sleep_regen_mul = 4;     // asleep in a bed (vodes/beds) it regenerates this much faster
#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "ui/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "eve/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_arguments_stats(ecs* world, char* args[], int count) {
    for (int i = 1; i < count; i++) {
        if (!strcmp(args[i], "--nouis")) {
            zox_disable(zox_id(character_name_labels_system));
            zox_disable(zox_id(healthbar_spawner_system));
            zox_log("+ [nouis] disabled character labels and healthbars");
        }
    }
}

static void process_launch_stats(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "stats"), argv)) {
            process_arguments_stats(world, argv, 3);
        }
    }
}

void import_stats(ecs* world) {
    zox_module(stats);
    zox_components_stats(world);
    zox_systems_stats(world);
    spawn_launch_arg(world, zox_lookup(world, "stats"), "--nouis");
    zox_on_add(process_launch_stats, [none] args.ArgInvoke);
    add_hook_spawn_prefabs(spawn_prefabs_stats);
    add_hook_spawn_prefabs(zox_events_stats);
    zox_add_module(statsui);
#ifdef zox_tests
    zox_tsts_stats(world);
#endif
}
