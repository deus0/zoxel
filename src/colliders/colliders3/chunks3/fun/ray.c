// the first solid cell a way from one point to another goes into: cell by cell along it, none skipped
//  - `along` how far (0 to 1), `normal` its face's, zero when it starts in one
static inline byte collider_grid3_ray(collider_grid3* grid, float3 from, float3 to, float* along, float3* normal) {
    const float3 way = float3_sub(to, from);
    int3 cell = collider_grid3_cell(grid, from);
    float next[3], each[3];     // how far to its next cell along each axis, and one cell more
    int step[3];
    for (byte i = 0; i < 3; i++) {
        const float w = float3_axis_value(way, i), at = float3_axis_value(from, i);
        const int c = int3_axis_value(cell, i);
        step[i] = (w > 0) - (w < 0);
        each[i] = step[i] ? grid->scale / fabsf(w) : FLT_MAX;
        next[i] = step[i] ? ((c + (step[i] > 0)) * grid->scale - at) / w : FLT_MAX;
    }
    *along = 0;
    *normal = float3_zero;
    while (!collider_grid3_solid(grid, cell)) {
        const byte axis = next[0] <= next[1] && next[0] <= next[2] ? 0 : next[1] <= next[2] ? 1 : 2;
        if (next[axis] > 1) {
            return 0;
        }
        *along = next[axis];
        *normal = float3_zero;
        *float3_axis(normal, axis) = -step[axis];
        *int3_axis(&cell, axis) += step[axis];
        next[axis] += each[axis];
    }
    return 1;
}
