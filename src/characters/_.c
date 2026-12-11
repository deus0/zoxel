byte zox_no_humanoids = 0;

#include "set/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "dbg/_.c"
#include "jump/_.c"
#include "characters2/_.c"
#include "characters3/_.c"
#include "fun/buttons.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_launch_characters(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "characters"), argv)) {
            process_arguments_characters(world, argv, 3);
        }
    }
}

void import_characters(ecs* world) {
    zox_module(characters);
    zox_launch_help("Game",
        "        --nonpcs            no npcs (--nonpc)\n"
        "        --nohumans          no humanoid npcs (villagers)\n");
    zox_components_characters(world);
    static const char* launch_args[] = { "--nonpc", "--nonpcs", "--maxnpcs", "--nohumans" };
    spawn_launch_args(world, zox_lookup(world, "characters"), launch_args, 4);
    zox_on_add(process_launch_characters, [none] args.ArgInvoke);
    spawn_prefabs_characters(world);
    zox_add_module(jumps);
    zox_add_module(characters2);
    zox_add_module(characters3);
#ifdef zox_tests
    zox_tsts_characters(world);
#endif
}
