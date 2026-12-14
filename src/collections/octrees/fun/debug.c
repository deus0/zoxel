// Debug helpers: a node count, an invariant check and a dump, any octree type (tst octree_validate)

// every node in the tree, node itself included (a linked node is one)
static uint octree_count_nodes(const void* node, size_t stride, size_t type_offset) {
    uint count = 1;
    void* kids = octree_children(node, type_offset);
    if (kids) {
        for (byte i = 0; i < octree_length; i++) {
            count += octree_count_nodes(octree_child(kids, i, stride), stride, type_offset);
        }
    }
    return count;
}

// a node's broken invariant, NULL if none
//  - children only above max_depth (the tree's depth), 8 byte aligned (one malloc)
//  - linked trees (a type_offset): a type is closed (0) or node_type_instance, a linked node holds its OctreeLink
static inline const char* octree_node_error(const void* node, size_t type_offset, byte depth, byte max_depth) {
    const byte type = type_offset ? *(const byte*)((const char*) node + type_offset) : node_type_closed;
    const void* ptr = *(void* const*) node;
    if (type != node_type_closed && type != node_type_instance) {
        return "type neither closed nor linked";
    }
    if (type == node_type_instance) {
        return ptr ? NULL : "linked without its link";
    }
    if (ptr && depth >= max_depth) {
        return "children below the tree's depth";
    }
    if ((uintptr_t) ptr & 7) {
        return "children not aligned";
    }
    return NULL;
}

static uint octree_validate_node(const void* node, size_t stride, size_t type_offset, byte depth, byte max_depth,
    byte3 position, uint errors)
{
    const char* error = octree_node_error(node, type_offset, depth, max_depth);
    if (error) {
        if (errors < 8) {
            zox_loge("[octree_validate] %s: depth [%i] position [%ix%ix%i] value [%i]",
                error, depth, position.x, position.y, position.z, octree_value(node));
        }
        return errors + 1;
    }
    void* kids = octree_children(node, type_offset);
    if (kids) {
        for (byte i = 0; i < octree_length; i++) {
            errors = octree_validate_node(octree_child(kids, i, stride), stride, type_offset, depth + 1, max_depth,
                octree_child_position(position, i), errors);
        }
    }
    return errors;
}

// the tree's broken invariants counted (the first 8 logged), 0 for a valid tree
static inline uint octree_validate(const void* node, size_t stride, size_t type_offset, byte max_depth) {
    return node ? octree_validate_node(node, stride, type_offset, 0, max_depth, byte3_zero, 0) : 0;
}

static void octree_dump_node(const void* node, size_t stride, size_t type_offset, byte depth, byte max_depth,
    byte3 position)
{
    void* kids = octree_children(node, type_offset);
    zox_log("%*s[%i] %ix%ix%i value [%i]%s", depth * 2, "", depth, position.x, position.y, position.z,
        octree_value(node), octree_is_linked(node, type_offset) ? " linked" : kids ? " open" : "");
    if (kids && depth < max_depth) {
        for (byte i = 0; i < octree_length; i++) {
            octree_dump_node(octree_child(kids, i, stride), stride, type_offset, depth + 1, max_depth,
                octree_child_position(position, i));
        }
    }
}

// logs a tree, a line a node (its depth, position, value, open or linked), no deeper than max_depth
static inline void octree_dump(const void* node, size_t stride, size_t type_offset, byte max_depth) {
    if (node) {
        octree_dump_node(node, stride, type_offset, 0, max_depth, byte3_zero);
    }
}
