/*
 * +------------------------------------------------------------------+
 * | Zox Module: Portals                                              |
 * |                                                                  |
 * |  Doorways - Pairs - Views - Traversal                            |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - two places joined: each shows what's past the other, and what goes in one comes out of the other
 *      - knows nothing of what opens them (skills/portals does)
 *      - doc/modules/portals.md
 *
 * */
#include "set/_.c"
#include "mat/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_portals(ecs* world) {
    zox_module(portals);
    zox_launch_help("Graphics",
        "        --portal-scale <n>  a portal's view to the screen's resolution, 0.1 to 1\n"
        "        --portal-distance <n>  metres a portal shows its view from, 0 never\n"
        "        --portal-rate <n>   frames to a portal's view, 1 every one\n"
        "        --portal-views <n>  portals a camera sees through at once, its nearest\n"
        "        --portal-depth <n>  portals seen through one in another, 1 to 16\n"
        "        --portal-far <n>    chunks streamed round the way out of a portal by you\n");
    static const char* launch_args[] = { "--portal-scale", "--portal-distance", "--portal-rate", "--portal-views", "--portal-depth", "--portal-far" };
    spawn_launch_args(world, zox_lookup(world, "portals"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
    zox_components_portals(world);
    zox_events_portals(world);
    zox_prefabs_portals(world);
    zox_systems_portals(world);
#ifdef zox_tests
    zox_tsts_portals(world);
#endif
}
