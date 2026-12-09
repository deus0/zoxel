static entity zox_tst_launch_owner_a;
static entity zox_tst_launch_owner_b;
static uint zox_tst_launch_count_a;
static uint zox_tst_launch_count_b;

static void zox_tst_launch_event_a(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_tst_launch_owner_a, argv)) {
            zox_tst_launch_count_a++;
            zox_tst_check(!strcmp(argv[2], "42"), "the first launch observer got [%s]", argv[2]);
        }
    }
}

static void zox_tst_launch_event_b(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_tst_launch_owner_b, argv)) {
            zox_tst_launch_count_b++;
            zox_tst_check(!strcmp(argv[2], "42"), "the second launch observer got [%s]", argv[2]);
        }
    }
}

static byte zox_tst_launch_args_ready(ecs* world) {
    char* argv[] = { "zoxel", "--value", "42" };
    process_launch_arguments(world, argv, 3);
    return 1;
}

static void zox_tst_launch_args_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_launch_count_a == 1, "the first owner received [%u] requests", zox_tst_launch_count_a);
    zox_tst_check(zox_tst_launch_count_b == 1, "the second owner received [%u] requests", zox_tst_launch_count_b);
}

static void zox_tsts_launch_args(ecs* world) {
    zox_tst_launch_owner_a = zox_new();
    zox_tst_launch_owner_b = zox_new();
    spawn_launch_arg(world, zox_tst_launch_owner_a, "--value");
    spawn_launch_arg(world, zox_tst_launch_owner_b, "--value");
    zox_on_add(zox_tst_launch_event_a, [none] args.ArgInvoke);
    zox_on_add(zox_tst_launch_event_b, [none] args.ArgInvoke);
    zox_tst_add("launch_args", zox_tst_launch_args_ready, zox_tst_launch_args_check, 10);
}
