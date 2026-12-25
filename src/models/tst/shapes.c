// model shape helpers: a model's voxels as a grid, its pieces, mirroring and layers, the checks of a shape (one piece,
//  mirrored, a neck, a pinch, specks on its surface); a realm's model by name
//  - model_shapes (model_shapes.c) checks the shape nodes on its own graphs, realm_models (gam/zoxel/characters/tst/models) a
//    game's generated models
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

// a model in one piece, something in it, mirrored left to right if asked (solid or not, colours may differ: eyes)
void zox_tst_shape_whole(const zox_tst_grid* g, const char* name, byte mirrored) {
    int solid, pieces, biggest;
    zox_tst_grid_pieces(g, &solid, &pieces, &biggest);
    zox_log("[tst] model [%s] [%i] voxels a side, [%i] solid in [%i] pieces (biggest [%i])", name, g->length, solid, pieces,
        biggest);
    zox_tst_check(solid > 0, "model [%s] is empty", name);
    zox_tst_check(pieces == 1, "model [%s] is in [%i] pieces, [%i] voxels apart from its biggest", name, pieces,
        solid - biggest);
    if (mirrored) {
        const int differ = zox_tst_grid_asymmetry(g);
        zox_tst_check(differ == 0, "model [%s] isn't mirrored left to right, [%i] voxels differ", name, differ);
    }
}

// a head: a neck at the bottom, centred, narrower than the head, the widest above it; eyes (voxel 2) on its face (+z)
void zox_tst_shape_head(const zox_tst_grid* g, const char* name) {
    int bottom = -1, widest = 0, widest_y = 0, top = -1, middle = 0;
    for (int y = 0; y < g->length; y++) {
        int lower, upper;
        zox_tst_grid_layer(g, y, &lower, &upper);
        if (upper < 0) {
            continue;
        }
        if (bottom < 0) {
            bottom = y;
            middle = lower + upper;  // doubled
        }
        top = y;
        if (upper - lower + 1 > widest) {
            widest = upper - lower + 1;
            widest_y = y;
        }
    }
    if (bottom < 0) {
        zox_tst_check(0, "the head [%s] is empty", name);
        return;
    }
    int neck_lower, neck_upper;
    zox_tst_grid_layer(g, bottom, &neck_lower, &neck_upper);
    const int neck_width = neck_upper - neck_lower + 1;
    int head_lower, head_upper;
    zox_tst_grid_layer(g, widest_y, &head_lower, &head_upper);
    const int head_middle = head_lower + head_upper;  // doubled
    const int height = top - bottom + 1;
    // a neck is a column: its bottom fifth all narrow (a round chin's bottom tip is narrow, then widens fast)
    int neck_widest = 0;
    for (int y = bottom; y < bottom + int_max(2, height / 5); y++) {
        int lower, upper;
        zox_tst_grid_layer(g, y, &lower, &upper);
        neck_widest = int_max(neck_widest, upper - lower + 1);
    }
    zox_log("[tst] head [%s]: neck [%i] wide (its column up to [%i]), head [%i] wide at [%i], [%i] high", name,
        neck_width, neck_widest, widest, widest_y - bottom, height);
    zox_tst_check(neck_widest * 2 <= widest, "the head [%s]'s bottom fifth is up to [%i] wide of its widest [%i]: no neck",
        name, neck_widest, widest);
    zox_tst_check(abs(middle - head_middle) <= 1, "the head [%s]'s neck isn't under its middle", name);
    zox_tst_check(widest_y - bottom >= height / 3, "the head [%s]'s widest is at [%i] of [%i] high, not above a neck",
        name, widest_y - bottom, height);
    int eyes_seen = 0;
    for (int x = 0; x < g->length; x++)
    for (int y = 0; y < g->length; y++)
    for (int z = 0; z < g->length; z++) {
        eyes_seen += zox_tst_grid_get(g, x, y, z) == 2 && !zox_tst_grid_get(g, x, y, z + 1);
    }
    zox_log("[tst] head [%s]: [%i] eye voxels on its face", name, eyes_seen);
    zox_tst_check(eyes_seen >= 2, "the head [%s]'s eyes don't show on its face ([%i] voxels)", name, eyes_seen);
}

// its narrowest layer, as a percent of the smaller of the biggest layers below and above it (100: no pinch): a body of
//  lobes whose parts don't join pinches
int zox_tst_shape_pinch(const zox_tst_grid* g, const char* name, int* worst_y) {
    int* areas = calloc(g->length, sizeof(int));
    for (int y = 0; y < g->length; y++)
    for (int x = 0; x < g->length; x++)
    for (int z = 0; z < g->length; z++) {
        areas[y] += zox_tst_grid_get(g, x, y, z) != 0;
    }
    int worst = 100;
    *worst_y = -1;
    for (int y = 1; y < g->length - 1; y++) {
        if (!areas[y]) {
            continue;
        }
        int below = 0, above = 0;
        for (int b = 0; b < y; b++) below = int_max(below, areas[b]);
        for (int a = y + 1; a < g->length; a++) above = int_max(above, areas[a]);
        const int around = int_min(below, above);
        if (around > 0 && (100 * areas[y]) / around < worst) {
            worst = (100 * areas[y]) / around;
            *worst_y = y;
        }
    }
    const size_t profile_size = (size_t) g->length * 12 + 1;
    char* profile = calloc(profile_size, 1);
    for (int y = 0, at = 0; y < g->length; y++) {
        at += snprintf(profile + at, profile_size - at, " %i", areas[y]);
    }
    zox_log("[tst] [%s] layers (bottom up):%s", name, profile);
    free(profile);
    zox_log("[tst] [%s]: narrowest layer [%i]%% of the layers around it, at [%i]", name, worst, *worst_y);
    free(areas);
    return worst;
}

// voxels of a value sitting on the surface: touching air on 5 sides (a sprinkle's crumbs)
int zox_tst_shape_specks(const zox_tst_grid* g, byte voxel) {
    int specks = 0;
    for (int x = 0; x < g->length; x++)
    for (int y = 0; y < g->length; y++)
    for (int z = 0; z < g->length; z++) {
        if (zox_tst_grid_get(g, x, y, z) != voxel) {
            continue;
        }
        const int air = !zox_tst_grid_get(g, x + 1, y, z) + !zox_tst_grid_get(g, x - 1, y, z) +
            !zox_tst_grid_get(g, x, y + 1, z) + !zox_tst_grid_get(g, x, y - 1, z) +
            !zox_tst_grid_get(g, x, y, z + 1) + !zox_tst_grid_get(g, x, y, z - 1);
        specks += air == 5;
    }
    return specks;
}

// voxels of a value
int zox_tst_grid_count(const zox_tst_grid* g, byte voxel) {
    int count = 0;
    for (int i = 0; i < g->length * g->length * g->length; i++) {
        count += g->voxels[i] == voxel;
    }
    return count;
}

// a realm child named base (its name, or base_<id>): head, not head2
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
