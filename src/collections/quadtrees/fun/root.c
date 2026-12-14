// Root Traversal Functions

typedef enum {
    QUADTREE_WALK_STOP,   // stop at deepest existing node
    QUADTREE_WALK_OPEN    // allocate missing children
} quadtree_walk_mode;

// walks from node to target_depth at position
//  - STOP: returns the deepest existing node (a closed node above target_depth)
//  - OPEN: allocates missing children down to target_depth, NULL if a child can't be opened
//      - inherit: new children take their parent's value, else 0
static inline void *walk_quadtree(
    void *node,
    byte target_depth,
    byte2 position,
    size_t stride,
    quadtree_walk_mode mode,
    byte inherit)
{
    if (!node) {
        return NULL;
    }
    ushort length = 1 << target_depth;
    if (position.x >= length ||
        position.y >= length) {
        return NULL;
    }
    for (byte depth = 0; depth < target_depth; depth++) {
#ifdef zox_safety_checks
        if (((uintptr_t) node & 7) != 0) {
            return NULL;
        }
#endif
        void *children = quadtree_children(node);
        if (!children) {
            if (mode == QUADTREE_WALK_STOP) {
                return node;
            }
            if (!quadtree_open(node, stride)) {
                return NULL;
            }
            // quadtree_open gives children the parent's value, without inherit they get 0
            if (!inherit) {
                void *kids = *(void **) node;
                for (byte i = 0; i < 4; i++) {
                    quadtree_set_value(quadtree_child(kids, stride, i), 0);
                }
            }
            children = *(void **) node;
        }
        byte shift = target_depth - depth - 1;
        byte index = (position.x >> shift & 1) |
                      (position.y >> shift & 1) << 1;
        node = quadtree_child(children, stride, index);
        if (shift) {
            byte mask = (1u << shift) - 1u;
            position.x &= mask;
            position.y &= mask;
        }
    }
    return node;
}

static inline const void *get_quadtree(
    const void *node,
    byte target_depth,
    byte2 position,
    size_t stride)
{
    return walk_quadtree((void *) node, target_depth, position, stride, QUADTREE_WALK_STOP, 0);
}

static inline void *open_quadtree_node(
    void *node,
    byte target_depth,
    byte2 position,
    size_t stride)
{
    return walk_quadtree(node, target_depth, position, stride, QUADTREE_WALK_OPEN, 1);
}

// opens down to target_depth and sets value there, inherit: new children take their parent's value (else 0)
static inline void *set_quadtree_value(
    void *node,
    byte target_depth,
    byte2 position,
    byte value,
    byte inherit,
    size_t stride)
{
    node = walk_quadtree(node, target_depth, position, stride, QUADTREE_WALK_OPEN, inherit);
    if (node) {
        quadtree_set_value(node, value);
    }
    return node;
}

static inline byte get_quadtree_value(
    const void *node,
    byte target_depth,
    byte2 position,
    size_t stride)
{
    node = get_quadtree(node, target_depth, position, stride);
    return node ? quadtree_value(node) : 0;
}
