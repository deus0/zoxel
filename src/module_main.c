// The entry point of a module build only (bash bsh/build.sh zoxel --module <module>, bsh/tst.sh all --module): one
//  module and the modules it uses, tested alone. The game's is main.c.
//  - <module>.h, its universe: the build writes it (module_deps.sh --universe) beside the target, the headers of the
//    modules it uses and their imports (import_zox)
#include "defines.c"
#include "includes.c"
#include "_/_.h"
#define zox_module_universe_quote(x) #x
#define zox_module_universe_file(x) zox_module_universe_quote(x.h)
#include zox_module_universe_file(zox_module_universe)

int main(int argc, char* argv[]) {
    zox_module_start_ms = get_time_ms();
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
    } else if (zox_module_loop_requested) {
        main_loop(world);
    } else {
        update_ecs(world);
    }
    dispose_zox(world);
    return zox_exit_code;
}
