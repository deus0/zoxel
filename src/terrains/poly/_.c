/*
 * +------------------------------------------------------+
 * | Zox Module: Poly Terrains                            |
 * |                                                      |
 * |  Heightmaps - Low Poly - Islands                     |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - a grid of heights (PolyHeights), the surface its triangles draw (poly_height_at)
 *      - doc/plans/poly_terrains.md
 *
 * */

#include "set/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "eve/_.c"
#include "collisions/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_launch_poly_terrains(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "poly_terrains"), argv)) {
            process_arguments_poly_terrains(world, argv, 3);
        }
    }
}

void import_poly_terrains(ecs* world) {
    zox_module(poly_terrains);
    zox_components_poly_terrains(world);
    zox_systems_poly_collisions(world);
    add_hook_spawn_prefabs(spawn_prefabs_poly_terrains);
    add_hook_spawn_prefabs(zox_events_poly_terrains);
    static const char* launch_args[] = { "--poly-map", "--poly-seed", "--poly-out" };
    spawn_launch_args(world, zox_lookup(world, "poly_terrains"), launch_args, 3);
    zox_on_add(process_launch_poly_terrains, [none] args.ArgInvoke);
    zox_on_add(poly_map_boot_event, [none] core.Booted);
#ifdef zox_tests
    zox_tsts_poly_terrains();
#endif
}
