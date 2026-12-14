// Quadtree Node Basics
//  - a node is { void* ptr; byte value; }, ptr first, value right after it
//  - 2D: each node has 4 children (byte2 positions), no links

#define quadtree_value_offset sizeof(void*)

// a node's value, at quadtree_value_offset in every node type
static inline byte quadtree_value(const void* node) {
    return *(const byte*)((const char*) node + quadtree_value_offset);
}

static inline void quadtree_set_value(void* node, byte value) {
    *(byte*)((char*) node + quadtree_value_offset) = value;
}

// a child's position one depth down: its parent's doubled, offset by the child index
static inline byte2 quadtree_child_position(byte2 parent, byte index) {
    return (byte2) { parent.x * 2 + (index & 1), parent.y * 2 + (index >> 1) };
}

// NOTE: The only way to read a node's children, NULL for closed nodes
static inline void* quadtree_children(const void* node) {
    return *(void* const*) node;
}

static inline void* quadtree_child(void* node, size_t stride, byte index) {
    return (char*) node + index * stride;
}

static inline void quadtree_create(
    void* node,
    size_t stride,
    byte value)
{
    memset(node, 0, stride);
    quadtree_set_value(node, value);
}

// allocates 4 children with the node's value, node must be closed
static inline byte quadtree_open(
    void* node,
    size_t stride)
{
    void** ptr = (void**) node;
    if (*ptr) {
        return 0;
    }
    void* kids = zox_malloc(stride * 4);
    if (!kids) {
        return 0;
    }
    *ptr = kids;
    byte value = quadtree_value(node);
    for (byte i = 0; i < 4; i++) {
        quadtree_create(
            quadtree_child(kids, stride, i),
            stride,
            value);
    }
    return 1;
}

// frees all children below node, keeps node's value
static inline void quadtree_collapse(
    void* node,
    size_t stride)
{
    if (!node) {
        return;
    }
    void* kids = quadtree_children(node);
    if (!kids) {
        return;
    }
    for (byte i = 0; i < 4; i++) {
        quadtree_collapse(
            quadtree_child(kids, stride, i),
            stride);
    }
    zox_free(kids);
    *(void**) node = NULL;
}

// deep copy: dst gets src's structure and values, src untouched
static inline void quadtree_clone(
    void* dst,
    const void* src,
    size_t stride)
{
    memcpy(dst, src, stride);
    *(void**) dst = NULL;
    void* src_children = quadtree_children(src);
    if (!src_children) {
        return;
    }
    if (!quadtree_open(dst, stride)) {
        return;
    }
    void* dst_children = *(void**) dst;
    for (byte i = 0; i < 4; i++) {
        quadtree_clone(
            quadtree_child(dst_children, stride, i),
            quadtree_child(src_children, stride, i),
            stride);
    }
}

// hands everything (children, value) to dst, src is reset to default_value
static inline void quadtree_move(
    void* dst,
    void* src,
    size_t stride,
    byte default_value)
{
    memcpy(dst, src, stride);
    quadtree_create(src, stride, default_value);
}
