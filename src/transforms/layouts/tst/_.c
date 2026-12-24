// tst: layout_limits, the limits functions clamp positions and intersect clips as they say
//  - run: bash bsh/tst.sh layout_limits
static byte zox_tst_layout_limits_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_layout_limits_check(ecs* world) {
    (void) world;
    // intersect takes the max of the mins and the min of the maxes per axis, swapped gives the same
    const int4 a = { 0, 10, 0, 10 };
    const int4 b = { 5, 20, -5, 5 };
    const int4 clips = intersect_layout_clips(a, b);
    zox_tst_check(clips.x == 5 && clips.y == 10 && clips.z == 0 && clips.w == 5,
        "intersect of {0,10,0,10} and {5,20,-5,5} is [%i, %i, %i, %i]",
        clips.x, clips.y, clips.z, clips.w);
    const int4 swapped = intersect_layout_clips(b, a);
    zox_tst_check(swapped.x == 5 && swapped.y == 10 && swapped.z == 0 && swapped.w == 5,
        "swapping the clips gives [%i, %i, %i, %i]", swapped.x, swapped.y, swapped.z, swapped.w);

    // bound_to_parent of a 200x100 parent, 40x20 size, anchor .5 .5, keep = { min(48,40), min(48,20) } = { 40, 20 }:
    //   min x = -200*0.5 - 40/2 + 40 = -100 - 20 + 40 = -80    max x = 200*0.5 + 40/2 - 40 = 100 + 20 - 40 = 80
    //   min y = -100*0.5 - 20/2 + 20 = -50 - 10 + 20 = -40     max y = 100*0.5 - 20/2 = 50 - 10 = 40
    const int4 bounds = bound_to_parent((int2) { 200, 100 }, (int2) { 40, 20 }, (float2) { 0.5, 0.5 });
    zox_tst_check(bounds.x == -80 && bounds.y == 80 && bounds.z == -40 && bounds.w == 40,
        "bound_to_parent gave [%i, %i, %i, %i]", bounds.x, bounds.y, bounds.z, bounds.w);

    // bound_position2 clamps a position to those bounds
    int2 at_rest = { 0, 0 };
    bound_position2(&at_rest, bounds);
    zox_tst_check(at_rest.x == 0 && at_rest.y == 0,
        "a position inside the bounds is left alone, got [%i, %i]", at_rest.x, at_rest.y);
    int2 over = { 1000, 1000 };
    bound_position2(&over, bounds);
    zox_tst_check(over.x == 80 && over.y == 40,
        "1000, 1000 clamps to [%i, %i]", over.x, over.y);
    int2 under = { -1000, -1000 };
    bound_position2(&under, bounds);
    zox_tst_check(under.x == -80 && under.y == -40,
        "-1000, -1000 clamps to [%i, %i]", under.x, under.y);
}

static void zox_tsts_layouts(void) {
    zox_tst_add("layout_limits", zox_tst_layout_limits_ready, zox_tst_layout_limits_check, 10);
    zox_tst_set_setup("layout_limits", NULL, 1);
}
