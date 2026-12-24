// a world of cells kept in octrees, the trees round a body as its owner gathered them
//  - its owner says where the trees are and what each value is to a body; where there's no tree it's air
//  - a cell past the trees it holds is air too, and sets `missed`: its owner holds more and asks again

#define collider_cell_solid 1
#define collider_cell_open 2    // solid unless it's on in its tree's second one (a door)
#define collider_cell_step 4    // a body may be lifted a whole cell onto it (stairs)

typedef struct {
    const void* root;       // an octree's (collections), NULL where there's none
    const void* actives;    // a second one of the same cells, what's on in it, NULL when nothing is
    byte depth;             // 1 << depth cells a side, each over several of the grid's when it's coarser
} collider_tree3;

typedef struct {
    const collider_tree3* trees;    // along x, then y, then z
    int3 from, size;                // the block of them it holds, counted in trees
    const byte* cells;              // 256, what a cell is by its value (collider_cell_*)
    float scale;                    // a cell's size
    byte depth;                     // 1 << depth cells a side of a tree
    byte stride, type_offset, active_stride;    // its trees' nodes (collections)
    byte missed;                    // it was asked for a cell it doesn't hold
    const obb* hole;                // open where a cell's middle is in it (a body's ColliderHole), NULL for none
} collider_grid3;

// which cell a coordinate is in, rounded down: a plain (int) puts -0.3 in cell 0, not -1
static inline int collider_cell_index(float value, float scale) {
    const float f = value / scale;
    int i = (int) f;
    if ((float) i > f) {
        i--;
    }
    return i;
}

static inline int3 collider_grid3_cell(const collider_grid3* grid, float3 position) {
    return (int3) { collider_cell_index(position.x, grid->scale), collider_cell_index(position.y, grid->scale),
        collider_cell_index(position.z, grid->scale) };
}

// it holds the trees of a range of cells and `margin` more each way, for its owner to gather: how many
static inline int collider_grid3_hold(collider_grid3* grid, int3 from, int3 to, int margin) {
    const int most = 1 << 30;   // a body gone to nowhere holds something still
    from = (int3) { (int_max(from.x, -most) - margin) >> grid->depth, (int_max(from.y, -most) - margin) >> grid->depth,
        (int_max(from.z, -most) - margin) >> grid->depth };
    to = (int3) { (int_max(to.x, -most) + margin) >> grid->depth, (int_max(to.y, -most) + margin) >> grid->depth,
        (int_max(to.z, -most) + margin) >> grid->depth };
    grid->missed = 0;
    grid->from = from;
    grid->size = (int3) { to.x - from.x + 1, to.y - from.y + 1, to.z - from.z + 1 };
    return grid->size.x * grid->size.y * grid->size.z;
}

// a cell's tree and its place there, NULL for none
static inline const collider_tree3* collider_grid3_tree(collider_grid3* grid, int3 cell, byte3* local) {
    const uint x = (cell.x >> grid->depth) - grid->from.x, y = (cell.y >> grid->depth) - grid->from.y,
        z = (cell.z >> grid->depth) - grid->from.z;
    if (x >= (uint) grid->size.x || y >= (uint) grid->size.y || z >= (uint) grid->size.z) {
        grid->missed = 1;
        return NULL;
    }
    const collider_tree3* tree = &grid->trees[x + grid->size.x * (y + grid->size.y * z)];
    const int last = (1 << grid->depth) - 1, coarser = grid->depth > tree->depth ? grid->depth - tree->depth : 0;
    *local = (byte3) { (cell.x & last) >> coarser, (cell.y & last) >> coarser, (cell.z & last) >> coarser };
    return tree->root ? tree : NULL;
}

// a cell's value, 0 where there's no tree
static inline byte collider_grid3_value(collider_grid3* grid, int3 cell) {
    byte3 local;
    const collider_tree3* tree = collider_grid3_tree(grid, cell, &local);
    return tree ? get_octree_value(tree->root, tree->depth, local, grid->stride, grid->type_offset) : 0;
}

// what a cell is to a body (collider_cell_*), 0 for air
static inline byte collider_grid3_flags(collider_grid3* grid, int3 cell) {
    byte3 local;
    const collider_tree3* tree = collider_grid3_tree(grid, cell, &local);
    const byte flags = tree ? grid->cells[get_octree_value(tree->root, tree->depth, local, grid->stride, grid->type_offset)] : 0;
    if (flags & collider_cell_open && tree->actives && get_octree_value(tree->actives, tree->depth, local, grid->active_stride, 0)) {
        return 0;
    }
    return flags && grid->hole && obb_contains(grid->hole, (float3) { (cell.x + 0.5f) * grid->scale, (cell.y + 0.5f) * grid->scale,
        (cell.z + 0.5f) * grid->scale }) ? 0 : flags;
}

static inline byte collider_grid3_solid(collider_grid3* grid, int3 cell) {
    return collider_grid3_flags(grid, cell) & collider_cell_solid;
}

static inline byte collider_grid3_solid_at(collider_grid3* grid, float3 position) {
    return collider_grid3_solid(grid, collider_grid3_cell(grid, position));
}
