/*
 * +------------------------------------------------------------------+
 * | Zox Module: Sounds                                               |
 * |                                                                  |
 * |  Effects - Instruments - Voices - Channels                       |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#define zox_disable_sound_pool

#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "mix/output.c"
#include "pre/_.c"
#include "ins/file.c"
#include "ins/graph.c"
#include "ins/synth_graphs.c"
#include "io/_.c"
#include "wav/_.c"
#include "fun/_.c"
#include "bop/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "tool/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_launch_sounds(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "sounds"), argv)) {
            process_arguments_sounds(world, argv, 3);
        }
    }
}

void import_sounds(ecs* world) {
    zox_module(sounds);
    zox_launch_help("Audio",
        "        --nosounds          no sound effects (--nosound)\n");
    spinlock_init(&mixer_lock);
    zox_components_sounds(world);
    zox_systems_sounds(world);
    zox_module_dispose(dispose_sounds)
    static const char* launch_args[] = { "--nosound", "--nosounds", "--sounds-nodegraph-tool" };
    spawn_launch_args(world, zox_lookup(world, "sounds"), launch_args, 3);
    zox_on_add(process_launch_sounds, [none] args.ArgInvoke);
    import_sound_tool(world);
#ifdef zox_tests
    zox_tsts_sounds();
#endif
    spawn_prefabs_sounds(world);
    spawn_sound_graphs(world);
    spawn_instrument_graphs(world);
    spawn_file_type_sounds(world);
    zox_on_add(sound_file_register_event, [none] sounds.SoundFile, [none] saves.Loaded);
}
