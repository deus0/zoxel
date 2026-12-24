// a box, not turned, moved along an axis through a world of cells
#define collider_sweep_most 256.0f      // cells at most, a longer move stops early instead of skipping anything

// how far a box gets along one axis: every layer of cells on the way is looked at, the nearest first
//  - `distance` is the move wanted, then the one it has: 1 when something stopped it
//  - a solid cell ahead: it stops at its face
//  - one it's already in, on the side it's moving to (judged as the contacts are): it's pushed back out, never carried
//    deeper
static inline byte collider_grid3_sweep_axis(collider_grid3* grid, float3 centre, float3 half, byte axis, float* distance) {
    const float scale = grid->scale;
    const float half_cell = scale * 0.5f;
    float d = *distance;
    if (d == 0 || scale <= 0) {
        return 0;
    }
    const float skin = scale * 0.001f;
    const float most = collider_sweep_most * scale;
    if (d > most) d = most;
    if (d < -most) d = -most;
    *distance = d;
    const int direction = d > 0 ? 1 : -1;

    float3 lower = float3_subtract(centre, half);
    float3 upper = float3_add(centre, half);
    // in a little on the other axes, so a face it only rests on or slides along (the floor under it) doesn't stop it
    if (axis != 0) { lower.x += skin; upper.x -= skin; }
    if (axis != 1) { lower.y += skin; upper.y -= skin; }
    if (axis != 2) { lower.z += skin; upper.z -= skin; }
    // the face that leads, then the box stretched along the axis over the whole way
    const float leading = d > 0 ? float3_axis_value(upper, axis) : float3_axis_value(lower, axis);
    if (d > 0) {
        *float3_axis(&upper, axis) += d;
    } else {
        *float3_axis(&lower, axis) += d;
    }

    const int3 from = collider_grid3_cell(grid, lower);
    const int3 to = collider_grid3_cell(grid, upper);
    const byte axis_a = axis == 0 ? 1 : 0;
    const byte axis_b = axis == 2 ? 1 : 2;
    const int a_min = int3_axis_value(from, axis_a);
    const int a_max = int3_axis_value(to, axis_a);
    const int b_min = int3_axis_value(from, axis_b);
    const int b_max = int3_axis_value(to, axis_b);
    // from the trailing side: the layers it's already in first, then those ahead
    const int first = d > 0 ? int3_axis_value(from, axis) : int3_axis_value(to, axis);
    const int last = d > 0 ? int3_axis_value(to, axis) : int3_axis_value(from, axis);

    int3 cell = from;
    for (int layer = first; ; layer += direction) {
        *int3_axis(&cell, axis) = layer;
        // the face of this layer it would run into
        const float layer_lower = (float) layer * scale;
        const float face = d > 0 ? layer_lower : layer_lower + scale;
        const byte ahead = d > 0 ? (face >= leading - skin) : (face <= leading + skin);
        byte hit = 0;
        for (int a = a_min; a <= a_max && !hit; a++) {
            *int3_axis(&cell, axis_a) = a;
            for (int b = b_min; b <= b_max; b++) {
                *int3_axis(&cell, axis_b) = b;
                if (!collider_grid3_solid(grid, cell)) {
                    continue;
                }
                if (ahead) {
                    hit = 1;
                    break;
                }
                // already in this layer: as for a contact it only counts if this axis is the least overlap, the cell is
                //  on the side it's moving to, and the face it'd be pushed out through isn't buried
                const obb other = collider_cell_box(cell, scale);
                const float3 delta = float3_subtract(centre, other.centre);
                const float3 overlap = {
                    (half.x + half_cell) - float_abs(delta.x),
                    (half.y + half_cell) - float_abs(delta.y),
                    (half.z + half_cell) - float_abs(delta.z)
                };
                if (overlap.x <= 0 || overlap.y <= 0 || overlap.z <= 0) {
                    continue;
                }
                if (float3_least_axis(overlap) != axis) {
                    continue;   // a side contact, the push out's
                }
                const float delta_axis = float3_axis_value(delta, axis);
                if (d > 0 ? delta_axis >= 0 : delta_axis <= 0) {
                    continue;   // behind its middle, it's moving away from it
                }
                int3 neighbor = cell;
                *int3_axis(&neighbor, axis) -= direction;
                if (collider_grid3_solid(grid, neighbor)) {
                    continue;   // a buried face
                }
                hit = 1;
                break;
            }
        }
        if (hit) {
            // ahead: stopped at its face; already in it: pushed back out to its face
            float allowed = face - leading;
            if (d > 0 ? allowed > d : allowed < d) {
                allowed = d;
            }
            *distance = allowed;
            return 1;
        }
        if (layer == last) {
            break;
        }
    }
    return 0;
}
