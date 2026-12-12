#include "map.c"

static void process_launch_dungeons(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "dungeons"), argv)) {
            process_arguments_dungeon_map(world, argv, 3);
        }
    }
}

void zox_debug_dungeons(ecs* world) {
    static const char* launch_args[] = { "--dungeon-map", "--dungeon-seed", "--dungeon-out" };
    spawn_launch_args(world, zox_lookup(world, "dungeons"), launch_args, 3);
    zox_on_add(process_launch_dungeons, [none] args.ArgInvoke);
    zox_on_add(dungeon_map_boot_event, [none] core.Booted);
}
