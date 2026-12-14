// Tree Traversal Functions

// collapses node if its 4 children are closed leaves of one value
static inline byte reduce_quadtree_node(
    void* node,
    size_t stride)
{
    if (!node) {
        return 0;
    }
    void* kids = quadtree_children(node);
    if (!kids) {
        return 1;
    }
    for (byte i = 0; i < 4; i++) {
        reduce_quadtree_node(
            quadtree_child(kids, stride, i),
            stride);
    }
    byte first_value = quadtree_value(kids);
    for (byte i = 0; i < 4; i++) {
        void* child = quadtree_child(kids, stride, i);
        // NOTE: any child with children of its own blocks the collapse
        if (quadtree_children(child) ||
            quadtree_value(child) != first_value)
        {
            return 0;
        }
    }
    quadtree_set_value(node, first_value);
    quadtree_collapse(node, stride);
    return 1;
}

// counts node and every node below it
static inline size_t quadtree_count_nodes(
    const void* node,
    size_t stride)
{
    if (!node) {
        return 0;
    }
    size_t count = 1;
    void* kids = quadtree_children(node);
    for (byte i = 0; kids && i < 4; i++) {
        count += quadtree_count_nodes(
            quadtree_child(kids, stride, i),
            stride);
    }
    return count;
}

// builds the tree from a flat (1 << depth) by (1 << depth) array indexed x + y * length,
// then collapses uniform branches
static inline void quadtree_from_array(
    void* node,
    size_t stride,
    byte depth,
    const byte* values)
{
    ushort length = 1 << depth;
    for (ushort y = 0; y < length; y++) {
        for (ushort x = 0; x < length; x++) {
            set_quadtree_value(node, depth, (byte2) { x, y }, values[x + y * length], 1, stride);
        }
    }
    reduce_quadtree_node(node, stride);
}

// writes every cell's quadtree value into a flat (1 << depth) by (1 << depth) array indexed x + y * length
static inline void quadtree_to_array(
    const void* node,
    size_t stride,
    byte depth,
    byte* values)
{
    ushort length = 1 << depth;
    for (ushort y = 0; y < length; y++) {
        for (ushort x = 0; x < length; x++) {
            values[x + y * length] = get_quadtree_value(node, depth, (byte2) { x, y }, stride);
        }
    }
}
