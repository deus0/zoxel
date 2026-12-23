// a solid cell in a column (or row, across) of cells, between two places along it
static inline byte collider_grid2_line(collider_grid2* grid, int line, float from, float to, byte across) {
    const int last = (int) floorf((to - cell_skin) / grid->scale);
    for (int i = (int) floorf((from + cell_skin) / grid->scale); i <= last; i++) {
        if (across ? collider_grid2_solid(grid, i, line) : collider_grid2_solid(grid, line, i)) {
            return 1;
        }
    }
    return 0;
}

// a box's middle moved along an axis (across: up and down, over the row's cells), as far as the first solid cell
//  - other: its middle on the other axis
static inline float collider_grid2_sweep_axis(collider_grid2* grid, float from, float to, float half, float other, float other_half, byte across, byte* hit) {
    const float scale = grid->scale;
    *hit = 0;
    if (to > from) {
        const int last = (int) floorf((to + half - cell_skin) / scale);
        for (int line = (int) floorf((from + half - cell_skin) / scale) + 1; line <= last; line++) {
            if (collider_grid2_line(grid, line, other - other_half, other + other_half, across)) {
                *hit = 1;
                return line * scale - half;
            }
        }
    } else if (to < from) {
        const int last = (int) floorf((to - half + cell_skin) / scale);
        for (int line = (int) floorf((from - half + cell_skin) / scale) - 1; line >= last; line--) {
            if (collider_grid2_line(grid, line, other - other_half, other + other_half, across)) {
                *hit = 1;
                return (line + 1) * scale + half;
            }
        }
    }
    return to;
}

// a box's middle moved from one place to another: x, then y, so it slides along walls and floors
//  - hit: the axes something stopped it on
static inline float2 collider_grid2_sweep(collider_grid2* grid, float2 from, float2 to, float2 half, byte2* hit) {
    to.x = collider_grid2_sweep_axis(grid, from.x, to.x, half.x, from.y, half.y, 0, &hit->x);
    to.y = collider_grid2_sweep_axis(grid, from.y, to.y, half.y, to.x, half.x, 1, &hit->y);
    return to;
}

// a solid cell right under a box's feet
static inline byte collider_grid2_stands(collider_grid2* grid, float2 middle, float2 half) {
    const float feet = middle.y - half.y;
    const int row = (int) floorf((feet - cell_ground_gap) / grid->scale);
    const float gap = feet - (row + 1) * grid->scale;
    return gap <= cell_ground_gap && gap >= -cell_skin && collider_grid2_line(grid, row, middle.x - half.x, middle.x + half.x, 1);
}
