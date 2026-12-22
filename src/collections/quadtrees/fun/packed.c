// Packed Quadtrees: a map of bytes made whole, not edited a node at a time (that's the nodes above, base.c)
//  - no pointers: a bit a node for whether it splits (none for the smallest cells, they can't), then its leaves' values,
//    both from the root down, level by level. A node's children come at 1 + 4 for each split before it, so a walk only
//    counts bits
//  - a leaf holds what it's over the lowest value, in as few bits as the map's range needs. One value takes no memory
//    past the component, 8 bytes or less are held in it
//  - a node's value coarser than its leaves is its first corner's, all the way down: every coarser map is in it
//  - tst packed_quadtree, packed_quadtree_memory
typedef struct {
    union {
        byte* nodes;    // its splits, then its leaves
        byte few[8];    // or here if they fit
    };
    uint leaves;
    ushort side;        // its smallest cells along a side, a power of two, 0 not made
    byte low;           // its lowest value
    byte bits;          // a leaf's, 0 one value
} PackedQuadtree;

#define packed_quadtree_nodes_max(depth) (((1 << ((depth) + 1) * 2) - 1) / 3)

static inline byte packed_quadtree_depth(const PackedQuadtree* tree) {
    return __builtin_ctz(tree->side);
}

// the splits' bytes: a bit for each node that could split
static inline int packed_quadtree_splits_size(int side) {
    return ((side * side - 1) / 3 + 7) / 8;
}

// bytes held past the component's own fields
static inline int packed_quadtree_size(const PackedQuadtree* tree) {
    return tree->bits ? packed_quadtree_splits_size(tree->side) + (tree->leaves * tree->bits + 7) / 8 : 0;
}

static inline const byte* packed_quadtree_data(const PackedQuadtree* tree) {
    return packed_quadtree_size(tree) <= (int) sizeof(tree->few) ? tree->few : tree->nodes;
}

static inline void packed_quadtree_dispose(PackedQuadtree* tree) {
    if (packed_quadtree_size(tree) > (int) sizeof(tree->few)) {
        zox_free(tree->nodes);
    }
    *tree = (PackedQuadtree) { 0 };
}

static inline void packed_quadtree_clone(PackedQuadtree* dst, const PackedQuadtree* src) {
    if (dst == src) {
        return;
    }
    packed_quadtree_dispose(dst);
    *dst = *src;
    const int size = packed_quadtree_size(src);
    if (size > (int) sizeof(src->few)) {
        dst->nodes = zox_malloc(size);
        memcpy(dst->nodes, src->nodes, size);
    }
}

static inline byte packed_quadtree_leaf(const PackedQuadtree* tree, const byte* values, int index) {
    const int bit = index * tree->bits, shift = bit & 7;
    uint value = values[bit >> 3] >> shift;
    if (shift + tree->bits > 8) {
        value |= (uint) values[(bit >> 3) + 1] << (8 - shift);
    }
    return tree->low + (value & ((1u << tree->bits) - 1));
}

// the value over a cell of a map 1 << depth cells a side, its corner's if the tree's cells are smaller; 0 if not made
static inline byte packed_quadtree_value(const PackedQuadtree* tree, byte depth, byte2 position) {
    if (!tree->bits) {
        return tree->low;
    }
    const byte* splits = packed_quadtree_data(tree);
    const byte deepest = packed_quadtree_depth(tree);
    const uint x = depth > deepest ? position.x >> (depth - deepest) : position.x << (deepest - depth);
    const uint y = depth > deepest ? position.y >> (depth - deepest) : position.y << (deepest - depth);
    // down to its leaf: the splits before each node counted on from the last one's (a level's nodes are after its parents')
    int node = 0, before = 0, bytes = 0;
    for (byte level = 0; level < deepest; level++) {
        for (; bytes < node >> 3; bytes++) {
            before += __builtin_popcount(splits[bytes]);
        }
        const int split = before + __builtin_popcount(splits[bytes] & ((1u << (node & 7)) - 1));
        if (!(splits[bytes] >> (node & 7) & 1)) {
            return packed_quadtree_leaf(tree, splits + packed_quadtree_splits_size(tree->side), node - split);
        }
        const byte shift = deepest - level - 1;
        node = 1 + split * 4 + (x >> shift & 1) + (y >> shift & 1) * 2;
    }
    return packed_quadtree_leaf(tree, splits + packed_quadtree_splits_size(tree->side), node - (tree->leaves - 1) / 3);
}

// a cell of a finer map this has the value of already: the first corner of one of its own cells
static inline byte packed_quadtree_has(const PackedQuadtree* tree, byte depth, byte2 position) {
    const int cell = tree->side ? (1 << depth) / tree->side : 0;
    return cell > 1 && !((position.x | position.y) & (cell - 1));
}

// one value over all of it
static inline void packed_quadtree_fill(PackedQuadtree* tree, byte depth, byte value) {
    packed_quadtree_dispose(tree);
    *tree = (PackedQuadtree) { .side = 1 << depth, .leaves = 1, .low = value };
}

// made from a grid, x + y * its cells a side: a square of one value is one leaf
static inline void packed_quadtree_from_array(PackedQuadtree* tree, byte depth, const byte* values) {
    const int side = 1 << depth;
    // from the smallest cells up, whether each node is one value: a level's nodes as a grid, after its parents'
    byte whole[packed_quadtree_nodes_max(depth)];
    int level_start = packed_quadtree_nodes_max(depth) - side * side;
    memset(whole + level_start, 1, side * side);
    byte low = 255, high = 0;
    for (int i = 0; i < side * side; i++) {
        low = values[i] < low ? values[i] : low;
        high = values[i] > high ? values[i] : high;
    }
    if (low == high) {
        packed_quadtree_fill(tree, depth, low);
        return;
    }
    for (int level = depth - 1; level >= 0; level--) {
        const int length = 1 << level, half = side >> (level + 1);
        const byte* below = whole + level_start;
        level_start -= length * length;
        for (int y = 0; y < length; y++) for (int x = 0; x < length; x++) {
            const byte* child = below + x * 2 + y * 2 * length * 2;
            const byte* value = values + (x * 2 + y * 2 * side) * half;
            whole[level_start + x + y * length] = child[0] && child[1] && child[length * 2] && child[length * 2 + 1] &&
                value[0] == value[half] && value[0] == value[half * side] && value[0] == value[half * side + half];
        }
    }
    // then from its root down, each level's nodes after the last's
    byte splits[packed_quadtree_splits_size(side) + 1], leaves[side * side];
    memset(splits, 0, sizeof(splits));
    byte2 places[2][side * side];
    int count = 1, node = 0, leaves_count = 0;
    places[0][0] = byte2_zero;
    level_start = 0;
    for (byte level = 0; level <= depth; level++) {
        const int length = 1 << level, cell = side >> level;
        const byte2* now = places[level & 1];
        byte2* next = places[!(level & 1)];
        int next_count = 0;
        for (int i = 0; i < count; i++, node++) {
            const byte2 p = now[i];
            if (whole[level_start + p.x + p.y * length]) {
                leaves[leaves_count++] = values[(p.x + p.y * side) * cell];
                continue;
            }
            splits[node >> 3] |= 1 << (node & 7);
            for (byte k = 0; k < 4; k++) {
                next[next_count++] = quadtree_child_position(p, k);
            }
        }
        level_start += length * length;
        count = next_count;
    }
    packed_quadtree_dispose(tree);
    *tree = (PackedQuadtree) { .side = side, .leaves = leaves_count, .low = low, .bits = 32 - __builtin_clz(high - low) };
    const int size = packed_quadtree_size(tree), splits_size = packed_quadtree_splits_size(side);
    byte* data = size > (int) sizeof(tree->few) ? (tree->nodes = zox_malloc(size)) : tree->few;
    memcpy(data, splits, splits_size);
    memset(data + splits_size, 0, size - splits_size);
    for (int i = 0; i < leaves_count; i++) {
        const int bit = i * tree->bits, shift = bit & 7;
        const uint value = (uint) (leaves[i] - low) << shift;
        data[splits_size + (bit >> 3)] |= (byte) value;
        if (shift + tree->bits > 8) {
            data[splits_size + (bit >> 3) + 1] |= (byte) (value >> 8);
        }
    }
}

// its grid at a depth, x + y * its cells a side
static inline void packed_quadtree_to_array(const PackedQuadtree* tree, byte depth, byte* values) {
    const int side = 1 << depth;
    if (!tree->bits) {
        memset(values, tree->low, side * side);
        return;
    }
    for (int i = 0; i < side * side; i++) {
        values[i] = packed_quadtree_value(tree, depth, (byte2) { i % side, i / side });
    }
}
