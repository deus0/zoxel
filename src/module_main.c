#include "defines.c"
#include "includes.c"
#include "_/_.h"
#ifdef zox_tests
#include "controllers/tst/depreciated.c"
#endif
#include "universe.h"

int main(int argc, char* argv[]) {
    ecs* world = zox_ecs(argc, argv);
    if (!world) {
        return EXIT_FAILURE;
    }
    zox_ecs_settings(world, target_fps, get_cpu_count());
    zox_add_module(zox);
    process_launch_arguments(world, argv, argc);
    zox_tst_setup_selected();
    if (zox_tst_testing) {
        main_loop(world);
        zox_tst_main_ended();
    } else {
        update_ecs(world);
    }
    dispose_zox(world);
    return zox_exit_code;
}
