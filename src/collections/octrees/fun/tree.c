// Tree Traversal Functions
//  - linked nodes count as leaves with their value, they are never collapsed or walked into

static inline byte get_octree_max_value(
    const void* node,
    size_t stride,
    size_t type_offset)
{
    if (!node) {
        return 0;
    }
    byte max = octree_value(node);
    void* children = octree_children(node, type_offset);
    if (!children) {
        return max;
    }
    for (byte i = 0; i < octree_length; i++) {
        byte child_max = get_octree_max_value(
            octree_child(children, i, stride),
            stride,
            type_offset);
        if (child_max > max) {
            max = child_max;
        }
    }
    return max;
}

// collapses node if its 8 children are closed leaves of one value (not linked)
static inline byte collapse_octree_branch(
    void* node,
    size_t stride,
    size_t type_offset)
{
    if (!node) {
        return 0;
    }
    void* kids = octree_children(node, type_offset);
    if (!kids) {
        return 0;
    }
    byte first_value = octree_value(kids);
    for (byte i = 0; i < octree_length; i++) {
        void* child = octree_child(kids, i, stride);
        // NOTE: a link or children both use ptr, so any ptr blocks the collapse
        if (*(void**) child ||
            octree_is_linked(child, type_offset) ||
            octree_value(child) != first_value)
        {
            return 0;
        }
    }
    octree_set_value(node, first_value);
    zox_free(kids);
    *(void**) node = NULL;
    return 1;
}

// bottom up collapse of uniform branches, returns 1 if node itself collapsed
static inline byte reduce_octree_node(
    void* node,
    size_t stride,
    size_t type_offset)
{
    if (!node) {
        return 0;
    }
    void* kids = octree_children(node, type_offset);
    if (!kids) {
        return 0;
    }
    for (byte i = 0; i < octree_length; i++) {
        reduce_octree_node(
            octree_child(kids, i, stride),
            stride,
            type_offset);
    }
    return collapse_octree_branch(
        node,
        stride,
        type_offset);
}

// every value in a tree (each node's, open ones' too, as is_in_octree and get_octree_max_value read them) marked in
//  in[256], one walk: a palette's colours checked without a walk each
static inline void octree_values_in(const void* node, size_t stride, size_t type_offset, byte* in) {
    if (!node) {
        return;
    }
    in[octree_value(node)] = 1;
    void* children = octree_children(node, type_offset);
    if (!children) {
        return;
    }
    for (byte i = 0; i < octree_length; i++) {
        octree_values_in(octree_child(children, i, stride), stride, type_offset, in);
    }
}

static inline byte is_in_octree(
    const void* node,
    size_t stride,
    size_t type_offset,
    byte check)
{
    if (!node) {
        return 0;
    }
    if (octree_value(node) == check) {
        return 1;
    }
    void* children = octree_children(node, type_offset);
    if (!children) {
        return 0;
    }
    for (byte i = 0; i < octree_length; i++) {
        if (is_in_octree(
            octree_child(children, i, stride),
            stride,
            type_offset,
            check))
        {
            return 1;
        }
    }
    return 0;
}

// most popular value of 8 children, first found wins ties
//  - skip_air: air never wins (VoxelNode), so lods of thin solids stay visible
static inline byte octree_children_mode(
    void* kids,
    size_t stride,
    byte skip_air)
{
    byte child_values[octree_length];
    byte child_counts[octree_length] = { 0 };
    byte child_count = 0;
    for (byte i = 0; i < octree_length; i++) {
        byte value = octree_value(octree_child(kids, i, stride));
        byte j;
        for (j = 0; j < child_count; j++) {
            if (child_values[j] == value) {
                break;
            }
        }
        if (j == child_count) {
            child_values[child_count++] = value;
        }
        child_counts[j]++;
    }
    byte max_count = 0;
    byte mode_value = 0;
    for (byte i = 0; i < child_count; i++) {
        if (skip_air && !child_values[i]) {
            continue;
        }
        if (child_counts[i] > max_count) {
            max_count = child_counts[i];
            mode_value = child_values[i];
        }
    }
    return mode_value;
}

// NOTE: Optimizes octree by picking most popular value, parents become lod values
static inline void optimize_octree_node(
    void* node,
    size_t stride,
    size_t type_offset,
    byte skip_air)
{
    if (!node) {
        return;
    }
    void* kids = octree_children(node, type_offset);
    if (!kids) {
        return;
    }
    for (byte i = 0; i < octree_length; i++) {
        optimize_octree_node(
            octree_child(kids, i, stride),
            stride,
            type_offset,
            skip_air);
    }
    octree_set_value(node, octree_children_mode(kids, stride, skip_air));
}

// optimize + reduce in one bottom up pass, returns 1 if node itself collapsed
static inline byte optimize_reduce_octree_node(
    void* node,
    size_t stride,
    size_t type_offset,
    byte skip_air)
{
    if (!node) {
        return 0;
    }
    void* kids = octree_children(node, type_offset);
    if (!kids) {
        return 0;
    }
    for (byte i = 0; i < octree_length; i++) {
        optimize_reduce_octree_node(
            octree_child(kids, i, stride),
            stride,
            type_offset,
            skip_air);
    }
    octree_set_value(node, octree_children_mode(kids, stride, skip_air));
    return collapse_octree_branch(
        node,
        stride,
        type_offset);
}

// NOTE: Optimizes octree by picking highest value
static inline void reduce_to_max_octree_node(
    void* node,
    size_t stride,
    size_t type_offset)
{
    if (!node) {
        return;
    }
    void* kids = octree_children(node, type_offset);
    if (!kids) {
        return;
    }
    byte max_value = 0;
    for (byte i = 0; i < octree_length; i++) {
        void* child = octree_child(kids, i, stride);
        reduce_to_max_octree_node(
            child,
            stride,
            type_offset);
        byte value = octree_value(child);
        if (value > max_value) {
            max_value = value;
        }
    }
    octree_set_value(node, max_value);
}

static inline void get_octree_bounds_node(
    const void* node,
    size_t stride,
    size_t type_offset,
    byte3 position,
    byte size,
    byte3* bounds)
{
    if (!node) {
        return;
    }
    byte value = octree_value(node);
    void* children = octree_children(node, type_offset);
    // Solid leaf fills entire region
    if (!children) {
        if (!value) {
            return;
        }
        byte3 end = byte3_add(position, byte3_single(size));
        if (end.x > bounds->x) bounds->x = end.x;
        if (end.y > bounds->y) bounds->y = end.y;
        if (end.z > bounds->z) bounds->z = end.z;
        return;
    }
    byte half = size >> 1;
    for (byte i = 0; i < octree_length; i++) {
        byte3 child_position = position;
        if (i & 1) child_position.x += half;
        if (i & 2) child_position.y += half;
        if (i & 4) child_position.z += half;
        get_octree_bounds_node(
            octree_child(children, i, stride),
            stride,
            type_offset,
            child_position,
            half,
            bounds);
    }
}

static inline byte3 get_octree_bounds(
    const void* node,
    byte depth,
    size_t stride,
    size_t type_offset)
{
    byte3 bounds = byte3_zero;
    get_octree_bounds_node(
        node,
        stride,
        type_offset,
        byte3_zero,
        (byte)(1 << depth),
        &bounds);
    return bounds;
}

// copies src's values at target_depth into dst, opening dst's root first if src has children (clone_vox_system)
//  - depth: the depth the nodes are at, 0 for roots
static inline void octree_clone_at_depth(
    void* dst,
    const void* src,
    size_t stride,
    size_t type_offset,
    byte target_depth,
    byte depth)
{
    if (target_depth > 0 && depth == target_depth - 1 && octree_children(src, type_offset)) {
        open_octree_node(dst, 1, byte3_zero, stride, type_offset);
    }
    if (depth == target_depth) {
        octree_set_value(dst, octree_value(src));
        return;
    }
    void* src_kids = octree_children(src, type_offset);
    void* dst_kids = octree_children(dst, type_offset);
    if (!src_kids || !dst_kids) {
        return;
    }
    for (byte i = 0; i < octree_length; i++) {
        octree_clone_at_depth(
            octree_child(dst_kids, i, stride),
            octree_child(src_kids, i, stride),
            stride,
            type_offset,
            target_depth,
            depth + 1);
    }
}

// a face of the tree (axis 0 x, 1 y, 2 z; positive: its far side) reads the same at depth fine as at depth coarse
//  (coarse < fine, a lod change seen from that side): a closed node is one value through its cube, so only what's open
//  below coarse is walked, the face's half of its children (a lookup from the root for every fine cell was ~10us a
//  chunk face). level 0 and want 0 from the root
static inline byte octree_face_same_at_depths(const void* node, byte level, byte coarse, byte fine, byte axis,
    byte positive, byte want, size_t stride, size_t type_offset)
{
    if (level == coarse) {
        want = octree_value(node);
    }
    const void* children = octree_children(node, type_offset);
    if (!children || level == fine) {
        return level <= coarse || octree_value(node) == want;
    }
    for (byte i = 0; i < octree_length; i++) {
        if (((i >> axis) & 1) == positive && !octree_face_same_at_depths(octree_child((void*) children, i, stride),
            level + 1, coarse, fine, axis, positive, want, stride, type_offset))
        {
            return 0;
        }
    }
    return 1;
}
