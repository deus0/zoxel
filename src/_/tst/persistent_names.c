// tst: zox_set_persistent_name, a name that stays the same each session (src/_/flecs/mcr/names.c)
//  - sanitised: anything that would break a path becomes _
//  - unique under its parent: a second sibling gets _2
//  - stable when set again
//  - run: bash bsh/tst.sh persistent_names
static byte zox_tst_persistent_names_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_persistent_names_check(ecs* world) {
    const entity parent = zox_new();
    const entity first = zox_new();
    const entity second = zox_new();
    zox_tst_check(zox_set_parent(world, first, parent) && zox_set_parent(world, second, parent),
        "set_parent didn't return 1");
    zox_set_persistent_name(world, first, "magic hat");
    zox_tst_check(strcmp(ecs_get_name(world, first), "magic_hat") == 0,
        "the first name was not sanitised [%s]", ecs_get_name(world, first));
    zox_set_persistent_name(world, second, "magic hat");
    zox_tst_check(strcmp(ecs_get_name(world, second), "magic_hat_2") == 0,
        "the second name was not made unique under its parent [%s]", ecs_get_name(world, second));
    zox_set_persistent_name(world, first, "magic hat");
    zox_tst_check(strcmp(ecs_get_name(world, first), "magic_hat") == 0,
        "setting the name again changed it [%s]", ecs_get_name(world, first));
    zox_delete(parent); // its children go with it
}