// what trails over one target (UITrail) stacked up from it, none over another: each on those with a lower TrailStack by
//  their heights (Scale1), any number of any size
#define trail_stack_base 0.08f      // metres from the target's top to the first's bottom
#define trail_stack_gap 0.02f       // between two
#define trail_stack_speed 10.0f     // a second, how it eases to a new height as one under it comes, goes or resizes

// its middle's height over its target, two with the same TrailStack by which is older
static float trail_stack_height(ecs* world, entity e, entity target) {
    const byte place = zox_getv(e, TrailStack);
    float height = trail_stack_base + zox_getv(e, Scale1) / 2;
    zox_each_linked(world, FollowTargetLink, target, other) {
        if (other == e || !zox_has(other, TrailStack) || !zox_has(other, Scale1)) {
            continue;
        }
        const byte under = zox_getv(other, TrailStack);
        if (under < place || (under == place && other < e)) {
            height += zox_getv(other, Scale1) + trail_stack_gap;
        }
    }
    return height;
}

// eased to a height, there at once from none (just made)
static inline float trail_stack_ease(float from, float to) {
    return from ? from + (to - from) * float_min(1, zox_delta_time * trail_stack_speed) : to;
}
