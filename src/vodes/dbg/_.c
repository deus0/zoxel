#include "smash_view.c"

static void process_launch_vodes(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "vodes"), argv) && !strcmp(argv[1], "--smash-view")) {
            SmashView view = { .time = 0 };
            snprintf(view.out, sizeof(view.out), "%s", argv[2]);
            const entity e = zox_new();
            zox_set_ptr(e, SmashView, view);
        }
    }
}

void zox_debug_vodes(ecs* world) {
    zoxd(SmashView);
    zox_system_1(
        smash_view_system,
        zoxp_dbg_end,
        [out] vodes.SmashView
    );
    spawn_launch_arg(world, zox_lookup(world, "vodes"), "--smash-view");
    zox_on_add(process_launch_vodes, [none] args.ArgInvoke);
}
