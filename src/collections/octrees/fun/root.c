// Root Traversal Functions

typedef enum {
    OCTREE_WALK_STOP,   // stop at deepest existing node
    OCTREE_WALK_OPEN    // allocate missing children
} octree_walk_mode;

// walks from node to target_depth at position
//  - STOP: returns the deepest existing node (a closed or linked node above target_depth)
//  - OPEN: allocates missing children down to target_depth, NULL if a link is in the way
//      - inherit: new children take their parent's value, else 0
static inline void *walk_octree(
    void *node,
    byte target_depth,
    byte3 position,
    size_t stride,
    size_t type_offset,
    octree_walk_mode mode,
    byte inherit)
{
    if (!node) {
        return NULL;
    }
    ushort length = octree_size(target_depth);
    if (position.x >= length ||
        position.y >= length ||
        position.z >= length) {
        return NULL;
    }
    for (byte depth = 0; depth < target_depth; depth++) {
#ifdef zox_safety_checks
        if (((uintptr_t) node & 7) != 0) {
            return NULL;
        }
#endif
        void *children = octree_children(node, type_offset);
        if (!children) {
            if (mode == OCTREE_WALK_STOP) {
                return node;
            }
            // NOTE: can't open through a link, unlink it first
            if (octree_is_linked(node, type_offset) ||
                !octree_open(node, stride, inherit ? octree_value(node) : 0)) {
                return NULL;
            }
            children = *(void **) node;
        }
        byte shift = target_depth - depth - 1;
        byte index = byte3_octree_array_index((byte3){
            position.x >> shift,
            position.y >> shift,
            position.z >> shift
        });
        node = octree_child(children, index, stride);
        if (shift) {
            byte mask = (1u << shift) - 1u;
            position.x &= mask;
            position.y &= mask;
            position.z &= mask;
        }
    }
    return node;
}

static inline const void *get_octree(
    const void *node,
    byte target_depth,
    byte3 position,
    size_t stride,
    size_t type_offset)
{
    return walk_octree((void *) node, target_depth, position, stride, type_offset, OCTREE_WALK_STOP, 0);
}

static inline void *open_octree_node(
    void *node,
    byte target_depth,
    byte3 position,
    size_t stride,
    size_t type_offset)
{
    return walk_octree(node, target_depth, position, stride, type_offset, OCTREE_WALK_OPEN, 1);
}

// opens down to target_depth and sets value there, inherit: new children take their parent's value (else 0)
static inline void *set_octree_value(
    void *node,
    byte target_depth,
    byte3 position,
    byte value,
    byte inherit,
    size_t stride,
    size_t type_offset)
{
    node = walk_octree(node, target_depth, position, stride, type_offset, OCTREE_WALK_OPEN, inherit);
    if (node) {
        octree_set_value(node, value);
    }
    return node;
}

static inline byte get_octree_value(
    const void *node,
    byte target_depth,
    byte3 position,
    size_t stride,
    size_t type_offset)
{
    node = get_octree(node, target_depth, position, stride, type_offset);
    return node ? octree_value(node) : 0;
}

static inline byte3 byte3_offset_wrap(
    byte3 position,
    byte depth,
    sbyte3 offset,
    sbyte3 *chunk_offset)
{
    ushort size = octree_size(depth);
    sbyte3 result = {
        position.x + offset.x,
        position.y + offset.y,
        position.z + offset.z
    };
    chunk_offset->x = 0;
    chunk_offset->y = 0;
    chunk_offset->z = 0;
    if (result.x < 0) {
        chunk_offset->x = -1;
        result.x += size;
    } else if (result.x >= size) {
        chunk_offset->x = 1;
        result.x -= size;
    }
    if (result.y < 0) {
        chunk_offset->y = -1;
        result.y += size;
    } else if (result.y >= size) {
        chunk_offset->y = 1;
        result.y -= size;
    }
    if (result.z < 0) {
        chunk_offset->z = -1;
        result.z += size;
    } else if (result.z >= size) {
        chunk_offset->z = 1;
        result.z -= size;
    }
    return (byte3) {
        result.x,
        result.y,
        result.z
    };
}

// the min value of a node's leaves, an open node's own value is stale (set when it split), only its leaves count
static inline void octree_leaf_min(const void* node, size_t stride, size_t type_offset, byte* min) {
    const void* children = octree_children(node, type_offset);
    if (!children) {
        const byte value = octree_value(node);
        *min = value < *min ? value : *min;
        return;
    }
    for (byte i = 0; i < octree_length; i++) {
        octree_leaf_min(octree_child((void*) children, i, stride), stride, type_offset, min);
    }
}

static inline void octree_leaf_sum_above(const void* node, size_t stride, size_t type_offset, byte floor, double volume,
    double* sum, double* weight)
{
    const void* children = octree_children(node, type_offset);
    if (!children) {
        const byte value = octree_value(node);
        if (value > floor) {
            *sum += value * volume;
            *weight += volume;
        }
        return;
    }
    for (byte i = 0; i < octree_length; i++) {
        octree_leaf_sum_above(octree_child((void*) children, i, stride), stride, type_offset, floor, volume / 8, sum, weight);
    }
}

// a node's light read coarser than its leaves (a coarse lod): its brighter leaves' mean, by their size, above its
//  darkest (the solid voxels' darklight in a light tree: the lit air it holds), its darkest if they're all that
//  - was their max: a coarse cell took its brightest voxel's light, its lod drew far brighter than the finer ones
//    (102 to 248 swapping to the coarsest), lights flashed as lods swapped (tst chunk_mesh_flicker)
static inline byte octree_lit_leaf_mean(const void* node, size_t stride, size_t type_offset) {
    if (!octree_children(node, type_offset)) {
        return octree_value(node);
    }
    byte min = 255;
    octree_leaf_min(node, stride, type_offset, &min);
    double sum = 0, weight = 0;
    octree_leaf_sum_above(node, stride, type_offset, min, 1, &sum, &weight);
    return weight > 0 ? (byte) (sum / weight + 0.5) : min;
}

static inline byte octree_max_leaf_value(const void* node, size_t stride, size_t type_offset) {
    const void* children = octree_children(node, type_offset);
    if (!children) {
        return octree_value(node);
    }
    byte max = 0;
    for (byte i = 0; i < octree_length; i++) {
        const byte value = octree_max_leaf_value(octree_child((void*) children, i, stride), stride, type_offset);
        max = value > max ? value : max;
    }
    return max;
}

// A tree's voxels at target depth written into a grid of bytes (length a side, x then y then z), for systems that
//  read most of a tree: one walk, then plain indexing (doc/modules/octrees.md)
//  - the tree's corner sits at origin in the grid, cells outside the grid are skipped (a neighbour's border slab)
//  - a closed or linked node fills its whole cube, as walk_octree reads it
//  - leaf_max: an open node at the target depth gives its lit leaves' mean (lights, octree_lit_leaf_mean), else its own value
//  - stop: no deeper than this (a neighbour drawn at a coarser lod), its nodes fill their cubes at target's scale
static inline void octree_fill_grid_stop(
    const void* node,
    size_t stride,
    size_t type_offset,
    byte depth,
    byte target,
    int3 position,
    int3 origin,
    byte* grid,
    int length,
    byte leaf_max,
    byte stop)
{
    const int span = 1 << (target - depth);
    const int3 start = { origin.x + position.x * span, origin.y + position.y * span, origin.z + position.z * span };
    if (start.x >= length || start.y >= length || start.z >= length ||
        start.x + span <= 0 || start.y + span <= 0 || start.z + span <= 0)
    {
        return;
    }
    const void* kids = depth < target && depth < stop ? octree_children(node, type_offset) : NULL;
    if (kids) {
        for (byte i = 0; i < octree_length; i++) {
            octree_fill_grid_stop(octree_child((void*) kids, i, stride), stride, type_offset, depth + 1, target,
                octree_child_position_int3(position, i), origin, grid, length, leaf_max, stop);
        }
        return;
    }
    const byte value = leaf_max ? octree_lit_leaf_mean(node, stride, type_offset) :
        octree_value(node);
    const int x0 = start.x < 0 ? 0 : start.x, x1 = start.x + span > length ? length : start.x + span;
    const int y0 = start.y < 0 ? 0 : start.y, y1 = start.y + span > length ? length : start.y + span;
    const int z0 = start.z < 0 ? 0 : start.z, z1 = start.z + span > length ? length : start.z + span;
    for (int x = x0; x < x1; x++)
    for (int y = y0; y < y1; y++) {
        memset(grid + (x * length + y) * length + z0, value, z1 - z0);
    }
}

static inline void octree_fill_grid(const void* node, size_t stride, size_t type_offset, byte depth, byte target,
    int3 position, int3 origin, byte* grid, int length, byte leaf_max)
{
    octree_fill_grid_stop(node, stride, type_offset, depth, target, position, origin, grid, length, leaf_max, target);
}

// builds a closed tree from a grid (octree_fill_grid's layout: x, then y, then z, length each), the other way round:
//  a uniform cube a leaf of its value, else opened (its own value 0) and its 8 built. One pass, no walk a cell: a
//  body's combine wrote 400k voxels one walk each (doc/modules/octrees.md). high: the grid's 0 from it on (its data's
//  bounds), a cube past it a 0 leaf unread (a body fills a corner of its tree's cube)
static inline void octree_from_grid(void* node, size_t stride, size_t type_offset, byte depth, byte target,
    int3 position, const byte* grid, int length, int3 high)
{
    const int span = 1 << (target - depth);
    const int3 start = { position.x * span, position.y * span, position.z * span };
    if (start.x >= high.x || start.y >= high.y || start.z >= high.z) {
        octree_set_value(node, 0);
        return;
    }
    const byte value = grid[(start.x * length + start.y) * length + start.z];
    byte uniform = 1;
    for (int x = start.x; x < start.x + span && uniform; x++)
    for (int y = start.y; y < start.y + span && uniform; y++) {
        const byte* row = grid + (x * length + y) * length + start.z;
        for (int z = 0; z < span; z++) {
            if (row[z] != value) {
                uniform = 0;
                break;
            }
        }
    }
    if (uniform || !octree_open(node, stride, 0)) {
        octree_set_value(node, value);
        return;
    }
    octree_set_value(node, 0);
    void* kids = octree_children(node, type_offset);
    for (byte i = 0; i < octree_length; i++) {
        octree_from_grid(octree_child(kids, i, stride), stride, type_offset, depth + 1, target,
            octree_child_position_int3(position, i), grid, length, high);
    }
}

// NOTE: Gets voxel from neighbouring chunk if position crosses boundary
//  - leaf_max: a node above the leaves (a coarse lod reading a detailed tree) gives its lit leaves' mean, not its own value
static inline byte octree_getv_nearby(
    const void** octrees,
    spinlock** locks,
    byte3 position,
    byte depth,
    sbyte3 offset,
    size_t stride,
    size_t type_offset,
    byte oob_value,
    byte leaf_max)
{
    if (!octrees || depth >= 7) {
        return oob_value;
    }
    sbyte3 chunk_offset;
    byte3 local_position = byte3_offset_wrap(
        position,
        depth,
        offset,
        &chunk_offset
    );
    byte index = OCTREE_INDEX(
        chunk_offset.x,
        chunk_offset.y,
        chunk_offset.z
    );
    const void* root = octrees[index];
    spinlock* lock = locks[index];
    if (!root) {
        return oob_value;
    }
    if (!lock) {
        zox_loge("LOCK INVALID [%i]", index);
        return oob_value;
    }
    spin_lock_read(lock);
    const void* octree = get_octree(
        root,
        depth,
        local_position,
        stride,
        type_offset
    );
    const byte value = !octree ? oob_value :
        leaf_max ? octree_lit_leaf_mean(octree, stride, type_offset) :
        octree_value(octree);
    spin_unlock_read(lock);
    return value;
}

// dir ordering:
// 0 -X
// 1 +X
// 2 -Y
// 3 +Y
// 4 -Z
// 5 +Z
static inline const void* octree_get_adjacent_leaf(
    const void* root_node,
    const void** neighbors,
    byte dir,
    byte3 pos,
    byte depth,
    size_t stride,
    size_t type_offset)
{
    if (!root_node || dir > 5) {
        return NULL;
    }
    uint size = 1u << depth;
    uint max = size - 1;
    byte axis = dir >> 1;
    byte positive = dir & 1;
    byte coordinate =
        axis == 0 ? pos.x :
        axis == 1 ? pos.y :
                    pos.z;
    byte boundary = positive
        ? coordinate == max
        : coordinate == 0;
    // Crossed into neighbour chunk
    if (boundary) {
        if (!neighbors) {
            return NULL;
        }
        const void* neighbour = neighbors[dir];
        if (!neighbour) {
            return NULL;
        }
        byte3 neighbour_pos = pos;
        if (axis == 0) {
            neighbour_pos.x = positive ? 0 : max;
        } else if (axis == 1) {
            neighbour_pos.y = positive ? 0 : max;
        } else {
            neighbour_pos.z = positive ? 0 : max;
        }
        return get_octree(
            neighbour,
            depth,
            neighbour_pos,
            stride,
            type_offset
        );
    }
    // Same chunk
    if (axis == 0) {
        pos.x += positive ? 1 : -1;
    } else if (axis == 1) {
        pos.y += positive ? 1 : -1;
    } else {
        pos.z += positive ? 1 : -1;
    }
    return get_octree(
        root_node,
        depth,
        pos,
        stride,
        type_offset
    );
}
