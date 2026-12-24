// a body pushed back off a block is lifted onto it instead when its top is this many blocks (or less) over its feet
#ifndef physics3_step_up
#define physics3_step_up 0.5f
#endif
// or slid sideways this many blocks (or less) into a gap beside it
#ifndef physics3_slide
#define physics3_slide 0.25f
#endif

// A box at `position` is in a block it moved into along `axis`. Finds the smallest way out that isn't back:
// a lift along up onto the block (its feet to the next block boundary over them, up to physics3_step_up), a slide
// along another axis into a gap (an edge to the next boundary, up to physics3_slide), or a lift and a slide.
// Returns 1 and the offset when the box there is clear.
byte physics3_unblock(collider_grid3* grid,
        const obb* body, float3 position, float3 velocity, byte axis, byte up_axis, int up_sign, byte can_lift, float3* offset) {
    if (!collider_grid3_overlaps(grid, *body, position, collider_cell_solid)) {
        return 0;   // not in anything
    }
    const float3 half_extents = obb_bounds(body);
    const float scale = grid->scale;
    const float skin = scale * 0.001f;
    float3 lifts[3] = { float3_zero, float3_zero, float3_zero };
    int lift_count = 1;
    if (can_lift) {
        const float feet = (float) up_sign * float3_axis_value(position, up_axis) - float3_axis_value(half_extents, up_axis);
        const float lift = ceilf(feet / scale) * scale - feet;
        if (lift > skin && lift <= physics3_step_up * scale) {
            *float3_axis(&lifts[lift_count++], up_axis) = (float) up_sign * lift;
        }
        // a block more onto stairs
        if (lift <= physics3_step_up * scale && collider_grid3_overlaps(grid, *body, position, collider_cell_step)) {
            *float3_axis(&lifts[lift_count++], up_axis) = (float) up_sign * (lift + scale);
        }
    }
    float3 slides[5] = { float3_zero };
    int slide_count = 1;
    for (byte b = 0; b < 3; b++) {
        if (b == axis || b == up_axis) {
            continue;
        }
        const float lower = float3_axis_value(position, b) - float3_axis_value(half_extents, b);
        const float upper = float3_axis_value(position, b) + float3_axis_value(half_extents, b);
        const float shifts[2] = { ceilf(lower / scale) * scale - lower, floorf(upper / scale) * scale - upper };
        for (int k = 0; k < 2; k++) {
            // never against its way sideways (a body held under a view slid back and forth by a jagged wall)
            if (float_abs(shifts[k]) > skin && float_abs(shifts[k]) <= physics3_slide * scale &&
                    shifts[k] * float3_axis_value(velocity, b) >= 0) {
                slides[slide_count] = float3_zero;
                *float3_axis(&slides[slide_count], b) = shifts[k];
                slide_count++;
            }
        }
    }
    byte found = 0;
    float best = 0;
    for (int l = 0; l < lift_count; l++) {
        for (int k = 0; k < slide_count; k++) {
            if (!l && !k) {
                continue;
            }
            const float3 move = float3_add(lifts[l], slides[k]);
            const float length = float3_length(move);
            if (found && length >= best) {
                continue;
            }
            if (!collider_grid3_overlaps(grid, *body, float3_add(position, move), collider_cell_solid)) {
                found = 1;
                best = length;
                *offset = move;
            }
        }
    }
    return found;
}
