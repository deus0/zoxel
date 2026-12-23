/*
 * +------------------------------------------------------------------+
 * | Zox Module: Networking                                           |
 * |                                                                  |
 * |  Sockets - Packets - Connections - Transport - Synchronization   |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  TODO:
 *
 *      - Safe Packets for Connections
 *      - Pinging
 *      - Detect Disconnection on client or host
 *      - Add new client queue
 *          - respond to their message after confirming and spawning
 *
 */
#include "dat/_.c"
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_launch_networking(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "networking"), argv)) {
            process_arguments_networking(world, argv, 3);
        }
    }
}

void import_networking(ecs* world) {
    zox_module(networking);
    zox_launch_help("Networking",
        "    -x  --server            server mode\n"
        "        --client            client mode\n"
        "        --online            networking on\n"
        "        --offline           networking off\n"
        "        --lan               connect to the local ip\n");
    zoxd_components_networking(world);
    zoxd_systems_networking(world);
    static const char* launch_args[] = { "-x", "--server", "--client", "--offline", "--online", "--net-port", "--net-lose", "--fake-packets", "--lan" };
    spawn_launch_args(world, zox_lookup(world, "networking"), launch_args, 9);
    zox_on_add(process_launch_networking, [none] args.ArgInvoke);
    zox_on_add(networking_boot_event, [none] core.Booted);
    spawn_prefabs_networking(world);
#ifdef zox_tests
    zox_tsts_networking();
#endif
}