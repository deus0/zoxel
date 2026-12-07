#include "defines.c"
#include "includes.c"
#include "_/_.c"
#define zox_core_implementation_visible
#ifdef zox_tests
#include "controllers/tst/fixtures.h"
#endif
#include "universe.h"

int main(int argc, char* argv[]) {
    ecs* world = zox_ecs(argc, argv);
    if (!world) {
        return EXIT_FAILURE;
    }
    zox_ecs_settings(world, target_fps, get_cpu_count());
    zox_add_module(zox);
    run_hook_terminal_command(world, argv, argc);
    run_hook_spawn_prefabs(world);
    if (zox_tst_testing) {
        main_loop(world);
        zox_tst_main_ended();
    } else {
        update_ecs(world);
    }
    dispose_zox(world);
    return zox_exit_code;
}
