// manual test: trail_stack, the uis over a head never overlap (motion/sys/trail.c)
//  - 4 of different heights, linked out of order: piled in their places' order, a gap between each, the lowest off the head
//  - one resized, then one gone: the rest move to fit; their owner dead: they stay where they are
//  - run: bash bsh/tst.sh trail_stack
#define zox_tst_us_count 4

static void zox_tst_trail_stack_run(ecs* world) {
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    for (int i = 0; i < 180; i++) {
        zox_run(world, zox_id(trail_system));
    }
    zox_delta_time = previous_dt;
}

// each one's bottom a gap over the last's top, the head's the first
static void zox_tst_trail_stack_piled(ecs* world, const entity* uis, float head, const char* when) {
    float top = head + trail_stack_base - trail_stack_gap;
    for (int i = 0; i < zox_tst_us_count; i++) {
        if (!zox_valid(uis[i])) {
            continue;
        }
        const float y = zox_getv(uis[i], Position3D).y, half = zox_getv(uis[i], Scale1) / 2;
        zox_tst_check(fabsf(y - half - top - trail_stack_gap) < 0.001f, "%s: ui [%i]'s bottom at [%.3f], the top under it [%.3f]", when, i,
            y - half, top);
        top = y + half;
    }
}

static void zox_tst_trail_stack_check(ecs* world) {
    const float heights[zox_tst_us_count] = { 0.6f, 0.08f, 0.09f, 0.4f };
    const int made[zox_tst_us_count] = { 2, 0, 3, 1 };
    entity uis[zox_tst_us_count];
    const entity owner = zox_new();
    zox_setv(owner, Position3D, ((float3) { 3, 1, 2 }));
    zox_setv(owner, Bounds3D, float3_single(0.5f));
    for (int i = 0; i < zox_tst_us_count; i++) {
        const int place = made[i];
        const entity e = uis[place] = zox_new();
        zox_setv(e, Position3D, float3_zero);
        zox_setv(e, Scale1, heights[place]);
        zox_setv(e, UITrail, float3_zero);
        zox_setv(e, TrailStack, 1 + place);
        zox_link(world, e, FollowTargetLink, owner);
    }
    zox_tst_trail_stack_run(world);
    zox_tst_trail_stack_piled(world, uis, 1.5f, "made");
    zox_setv(uis[1], Scale1, 0.3f);
    zox_tst_trail_stack_run(world);
    zox_tst_trail_stack_piled(world, uis, 1.5f, "resized");
    zox_delete(uis[0]);
    zox_tst_trail_stack_run(world);
    zox_tst_trail_stack_piled(world, uis, 1.5f, "one gone");
    const float before = zox_getv(uis[3], Position3D).y;
    zox_add(owner, Dead);
    zox_delete(uis[1]);
    zox_tst_trail_stack_run(world);
    zox_tst_check(zox_getv(uis[3], Position3D).y == before, "a dead one's ui moved to [%.3f] from [%.3f]",
        zox_getv(uis[3], Position3D).y, before);
    zox_delete(uis[2]);
    zox_delete(uis[3]);
    zox_delete(owner);
}
