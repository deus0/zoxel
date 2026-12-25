/*
 * +------------------------------------------------------+
 * | Zox Module: Bones                                    |
 * |                                                      |
 * |  Skeletons - Joints - Poses - Animation - Hierarchy  |
 * |  ik: arms reaching for a point (ik/_.c)              |
 * |  handling: holding, dragging, pushing (handling/)    |
 * |                                                      |
 * +------------------------------------------------------+
 */
#include "sha/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "ik/com/_.c"
#include "handling/com/_.c"
#include "set/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "fun/_.c"
#include "ins/capsule_body.c"     // its bones bodies (fun/bodies.c)
#include "eve/_.c"
#include "ik/_.c"
#include "handling/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_launch_bones(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "bones"), argv)) {
            process_arguments_bones(world, argv, 3);
        }
    }
}

void import_bones(ecs* world) {
    zox_module(bones);
    zox_components_bones(world);
    zox_systems_bones(world);
    zox_add_module(ik);
    zox_add_module(handling);
    spawn_prefabs_bones(world);
    zox_events_bones(world);
    spawn_launch_arg(world, zox_lookup(world, "bones"), "--bones");
    zox_on_add(process_launch_bones, [none] args.ArgInvoke);
#ifdef zox_tests
    zox_tsts_bones(world);
#endif
}