// a turned box against a world of cells: its contacts, cell by cell in x, then y, then z
//  - the first of two as deep wins, so the order of the cells is part of the answer

// a cell's own box
static inline obb collider_cell_box(int3 cell, float scale) {
    const float half = scale * 0.5f;
    return obb_aligned(float3_add((float3) { cell.x * scale, cell.y * scale, cell.z * scale }, float3_single(half)), float3_single(half));
}

// the cells round a box (its axis aligned reach), `shrink` in from it on each side
static inline void collider_grid3_range(const collider_grid3* grid, const obb* box, float shrink, int3* from, int3* to) {
    const float3 reach = float3_sub(obb_bounds(box), float3_single(shrink));
    *from = collider_grid3_cell(grid, float3_sub(box->centre, reach));
    *to = collider_grid3_cell(grid, float3_add(box->centre, reach));
}

// is a box, moved to `centre`, in a cell of a kind (collider_cell_*)? A face it only touches doesn't count
static inline byte collider_grid3_overlaps(collider_grid3* grid, obb box, float3 centre, byte kind) {
    const float skin = grid->scale * 0.001f;
    box.centre = centre;
    int3 from, to, cell;
    obb_axes axes;
    axes.count = 0;
    collider_grid3_range(grid, &box, skin, &from, &to);
    for (cell.x = from.x; cell.x <= to.x; cell.x++) {
        for (cell.y = from.y; cell.y <= to.y; cell.y++) {
            for (cell.z = from.z; cell.z <= to.z; cell.z++) {
                if (!(collider_grid3_flags(grid, cell) & kind)) {
                    continue;
                }
                const obb other = collider_cell_box(cell, grid->scale);
                float3 normal;
                float depth;
                if (!axes.count) {
                    axes = obb_axes_new(&box, &other);
                }
                if (obb_axes_contact(&axes, float3_sub(box.centre, other.centre), &normal, &depth) && depth > skin) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// a box's deepest contact with a solid cell (separating axes, obb_contact), its way out and depth
//  - a buried face (the next cell over along the way out's main axis is solid: an inner seam or an edge's graze)
//    belongs to that neighbour, the cell is skipped, never pushed out another way (that axis' overlap is usually a
//    whole cell, which launches the box on top of it)
//  - `along`: only contacts whose way out is along it (the floor's), any without
static inline byte collider_grid3_deepest(collider_grid3* grid, const obb* box, const float3* along, float3* normal, float* depth) {
    byte found = 0;
    *depth = 0;
    int3 from, to, cell;
    obb_axes axes;
    axes.count = 0;
    collider_grid3_range(grid, box, 0, &from, &to);
    for (cell.x = from.x; cell.x <= to.x; cell.x++) {
        for (cell.y = from.y; cell.y <= to.y; cell.y++) {
            for (cell.z = from.z; cell.z <= to.z; cell.z++) {
                if (!collider_grid3_solid(grid, cell)) {
                    continue;
                }
                const obb other = collider_cell_box(cell, grid->scale);
                float3 n;
                float d;
                if (!axes.count) {
                    axes = obb_axes_new(box, &other);
                }
                if (!obb_axes_contact(&axes, float3_sub(box->centre, other.centre), &n, &d) || d <= *depth) {
                    continue;   // touching, not in it, or shallower
                }
                if (along && float3_dot(n, *along) <= 0.7f) {
                    continue;
                }
                const byte axis = float3_main_axis(n);
                int3 neighbor = cell;
                *int3_axis(&neighbor, axis) += float3_axis_value(n, axis) > 0 ? 1 : -1;
                if (collider_grid3_solid(grid, neighbor)) {
                    continue;
                }
                found = 1;
                *normal = n;
                *depth = d;
            }
        }
    }
    return found;
}
