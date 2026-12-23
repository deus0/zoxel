// a box, not turned, on a world of cells kept in quadtrees, its move swept an axis at a time so nothing passes through
//  - its owner says where the trees are and which values are solid; where there's no tree it's air
//  - it says how far a box gets and what it stands on, the answer is physics'

#define cell_skin 0.0005f        // an edge this close to a cell's side isn't in it
#define cell_ground_gap 0.01f    // stood on a cell this far under its feet

typedef struct {
    const void* root;   // a quadtree's (collections)
    int2 place;         // counted in trees
} collider_tree2;

typedef struct {
    const collider_tree2* trees;
    const collider_tree2* last; // the last one read, the next cell's most often
    int count;
    float scale;                // a cell's size
    byte depth, stride;         // a tree's, 1 << depth cells a side, and its nodes' size
    byte solid[256];            // by a cell's value
} collider_grid2;

static inline byte collider_grid2_solid(collider_grid2* grid, int x, int y) {
    const int2 place = { x >> grid->depth, y >> grid->depth };
    if (!grid->last || !int2_equals(place, grid->last->place)) {
        grid->last = NULL;
        for (int i = 0; i < grid->count && !grid->last; i++) {
            grid->last = int2_equals(place, grid->trees[i].place) ? &grid->trees[i] : NULL;
        }
    }
    const int side = 1 << grid->depth;
    const byte2 local = { x & (side - 1), y & (side - 1) };
    return grid->last && grid->solid[get_quadtree_value(grid->last->root, grid->depth, local, grid->stride)];
}

