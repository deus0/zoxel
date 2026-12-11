// model shape helpers: a model's voxels as a grid, its pieces, mirroring and layers; a realm's model by name
//  - the test of a realm's generated models (model_shapes) is the game's: gam/zoxel/tst/model_shapes.c
// a voxel grid read from a model's octree, for the shape checks
typedef struct {
    int length;
    byte depth;
    byte* voxels;
} zox_tst_grid;

static inline byte zox_tst_grid_get(const zox_tst_grid* g, int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= g->length || y >= g->length || z >= g->length) {
        return 0;
    }
    return g->voxels[x + g->length * (y + g->length * z)];
}

zox_tst_grid zox_tst_grid_read(ecs* world, entity vox) {
    zox_tst_grid g = { 0, 0, NULL };
    if (!zox_valid(vox) || !zox_has(vox, VoxelNode) || !zox_has(vox, NodeDepth)) {
        return g;
    }
    g.depth = zox_getv(vox, NodeDepth);
    g.length = octree_size(g.depth);
    g.voxels = calloc((size_t) g.length * g.length * g.length, 1);
    const VoxelNode* tree = zox_get(vox, VoxelNode);
    for (int x = 0; x < g.length; x++)
    for (int y = 0; y < g.length; y++)
    for (int z = 0; z < g.length; z++) {
        g.voxels[x + g.length * (y + g.length * z)] = getv_VoxelNode((VoxelNode*) tree, g.depth, (byte3) { x, y, z });
    }
    return g;
}

// solid voxels, and how many pieces they're in (6 neighbours)
void zox_tst_grid_pieces(const zox_tst_grid* g, int* solid, int* pieces, int* biggest) {
    const int volume = g->length * g->length * g->length;
    byte* seen = calloc(volume, 1);
    int* stack = malloc(sizeof(int) * volume);
    *solid = 0;
    *pieces = 0;
    *biggest = 0;
    for (int i = 0; i < volume; i++) {
        if (!g->voxels[i]) {
            continue;
        }
        (*solid)++;
        if (seen[i]) {
            continue;
        }
        (*pieces)++;
        int size = 0;
        int top = 0;
        stack[top++] = i;
        seen[i] = 1;
        while (top) {
            const int at = stack[--top];
            size++;
            const int x = at % g->length, y = (at / g->length) % g->length, z = at / (g->length * g->length);
            const int3 sides[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
            for (int s = 0; s < 6; s++) {
                const int nx = x + sides[s].x, ny = y + sides[s].y, nz = z + sides[s].z;
                if (!zox_tst_grid_get(g, nx, ny, nz)) {
                    continue;
                }
                const int n = nx + g->length * (ny + g->length * nz);
                if (!seen[n]) {
                    seen[n] = 1;
                    stack[top++] = n;
                }
            }
        }
        if (size > *biggest) {
            *biggest = size;
        }
    }
    free(seen);
    free(stack);
}

// solid voxels whose mirror across the solid's middle in x isn't solid
int zox_tst_grid_asymmetry(const zox_tst_grid* g) {
    int lower = g->length, upper = -1;
    for (int x = 0; x < g->length; x++)
    for (int y = 0; y < g->length; y++)
    for (int z = 0; z < g->length; z++) {
        if (zox_tst_grid_get(g, x, y, z)) {
            lower = int_min(lower, x);
            upper = int_max(upper, x);
        }
    }
    int differ = 0;
    for (int x = lower; x <= upper; x++)
    for (int y = 0; y < g->length; y++)
    for (int z = 0; z < g->length; z++) {
        differ += (zox_tst_grid_get(g, x, y, z) != 0) != (zox_tst_grid_get(g, lower + upper - x, y, z) != 0);
    }
    return differ;
}

// a layer's solid extent in x (y is up), -1 when empty
void zox_tst_grid_layer(const zox_tst_grid* g, int y, int* lower, int* upper) {
    *lower = g->length;
    *upper = -1;
    for (int x = 0; x < g->length; x++)
    for (int z = 0; z < g->length; z++) {
        if (zox_tst_grid_get(g, x, y, z)) {
            *lower = int_min(*lower, x);
            *upper = int_max(*upper, x);
        }
    }
}

// a realm child named base (its name, or base_<id>): Head, not Head2
byte zox_tst_shapes_named(const char* name, const char* base) {
    const size_t length = strlen(base);
    if (!name || strncmp(name, base, length) != 0) {
        return 0;
    }
    return name[length] == 0 || name[length] == '_';
}

entity zox_tst_shapes_find(ecs* world, entity realm, const char* base) {
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity child = it.entities[j];
            if (zox_tst_shapes_named(zox_getn(child), base) && zox_tst_model_views_mesh_of(world, child)) {
                zox_children_end(it);
                return child;
            }
        }
    }
    return 0;
}
