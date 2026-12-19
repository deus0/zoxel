// An octree type's functions: one line wrappers passing sizeof(T) and T's type offset to the generic functions (fun/)
//  - zox_octree_functions(T, default_value, type_offset): every type's set, zoxc_octree_* (octree.c) call it,
//      tests call it alone for a type without a component
//  - create_octree_optimizer(T, skip_air), zox_node_add_link(T): only the types that need them
//  - all pass T's type offset, so linked nodes are never walked into; value always follows ptr (octree_value_offset)

#define zox_octree_functions(T, default_value, type_offset_value)\
static const size_t octree_type_offset_##T = type_offset_value;\
_Static_assert(offsetof(T, value) == octree_value_offset, #T "'s value must follow its ptr");\
\
static inline void create_##T(T* node) { octree_create(node, sizeof(T), default_value); }\
static inline void close_##T(T* node) { octree_close(node, sizeof(T), octree_type_offset_##T); }\
static inline void collapse_##T(T* node) { octree_collapse(node, sizeof(T), octree_type_offset_##T); }\
static inline void clone_##T(T* dst, const T* src) { octree_clone(dst, src, sizeof(T), octree_type_offset_##T); }\
static inline void move_##T(T* dst, T* src) { octree_move(dst, src, sizeof(T), default_value); }\
static inline T* get_children_##T(const T* node) { return (T*) octree_children(node, octree_type_offset_##T); }\
static inline byte has_children_##T(const T* node) { return get_children_##T(node) != NULL; }\
static inline byte is_linked_##T(const T* node) { return octree_is_linked(node, octree_type_offset_##T); }\
static inline byte is_closed_##T(const T* node) { return node->ptr == NULL; }\
\
static inline const T* get_##T(const T* node, byte depth, byte3 position) {\
    return (const T*) get_octree(node, depth, position, sizeof(T), octree_type_offset_##T);\
}\
static inline T* getm_##T(T* node, byte depth, byte3 position) {\
    return (T*) get_octree(node, depth, position, sizeof(T), octree_type_offset_##T);\
}\
static inline byte getv_##T(const T* node, byte depth, byte3 position) {\
    return get_octree_value(node, depth, position, sizeof(T), octree_type_offset_##T);\
}\
static inline T* open_##T(T* node, byte depth, byte3 position) {\
    return (T*) open_octree_node(node, depth, position, sizeof(T), octree_type_offset_##T);\
}\
static inline T* open_one_##T(T* node) { return open_##T(node, 1, byte3_zero); }\
/* set_: new children take their parent's value, set_clean_: new children are 0 */\
static inline T* set_##T(T* node, byte depth, byte3 position, byte value) {\
    return (T*) set_octree_value(node, depth, position, value, 1, sizeof(T), octree_type_offset_##T);\
}\
static inline byte set_clean_##T(T* node, byte depth, byte3 position, byte value) {\
    return set_octree_value(node, depth, position, value, 0, sizeof(T), octree_type_offset_##T) != NULL;\
}\
\
static inline byte reduce_##T(T* node) { return reduce_octree_node(node, sizeof(T), octree_type_offset_##T); }\
static inline void optimize_by_max_##T(T* node) { reduce_to_max_octree_node(node, sizeof(T), octree_type_offset_##T); }\
static inline byte get_max_value_##T(const T* node) {\
    return get_octree_max_value(node, sizeof(T), octree_type_offset_##T);\
}\
static inline byte is_in_##T(const T* node, byte value) {\
    return is_in_octree(node, sizeof(T), octree_type_offset_##T, value);\
}\
static inline byte3 get_bounds_##T(const T* node, byte depth) {\
    return get_octree_bounds(node, depth, sizeof(T), octree_type_offset_##T);\
}\
static inline void clone_at_depth_##T(T* dst, const T* src, byte target_depth, byte depth) {\
    octree_clone_at_depth(dst, src, sizeof(T), octree_type_offset_##T, target_depth, depth);\
}\
\
/* neighbours: the node beside pos in dir (0 -x, 1 +x, 2 -y, 3 +y, 4 -z, 5 +z), from neighbors[dir] past the edge */\
static inline const T* get_neighbor_##T(const T* root, const T** neighbors, byte dir, byte3 pos, byte depth) {\
    return (const T*) octree_get_adjacent_leaf(root, (const void**) neighbors, dir, pos, depth, sizeof(T),\
        octree_type_offset_##T);\
}\
/* the value at position + offset, from the 27 trees around (OCTREE_INDEX), each under its lock */\
static inline byte getv_nearby_##T(const T** octrees, spinlock** locks, byte3 position, byte depth, sbyte3 offset,\
    byte oob_value)\
{\
    return octree_getv_nearby((const void**) octrees, locks, position, depth, offset, sizeof(T),\
        octree_type_offset_##T, oob_value, 0);\
}\
/* as getv_nearby_, a node above the leaves gives its lit leaves' mean (lights read at a coarser lod) */\
static inline byte getv_nearby_max_##T(const T** octrees, spinlock** locks, byte3 position, byte depth,\
    sbyte3 offset, byte oob_value)\
{\
    return octree_getv_nearby((const void**) octrees, locks, position, depth, offset, sizeof(T),\
        octree_type_offset_##T, oob_value, 1);\
}\
\
/* the face toward dir (as neighbours') the same at depth fine as at coarse (octree_face_same_at_depths) */\
static inline byte face_same_at_depths_##T(const T* node, byte coarse, byte fine, byte dir) {\
    return octree_face_same_at_depths(node, 0, coarse, fine, dir / 2, dir & 1, 0, sizeof(T), octree_type_offset_##T);\
}\
static inline uint count_nodes_##T(const T* node) { return octree_count_nodes(node, sizeof(T), octree_type_offset_##T); }\
static inline uint validate_##T(const T* node, byte depth) {\
    return octree_validate(node, sizeof(T), octree_type_offset_##T, depth);\
}\
static inline void dump_##T(const T* node, byte depth) { octree_dump(node, sizeof(T), octree_type_offset_##T, depth); }

// skip_air: air never wins the mode (voxels), 0 for plain values (lights, sides)
#define create_octree_optimizer(T, skip_air)\
static inline void optimize_##T(T* node) {\
    optimize_octree_node(node, sizeof(T), octree_type_offset_##T, skip_air);\
}\
static inline byte optimize_reduce_##T(T* node) {\
    return optimize_reduce_octree_node(node, sizeof(T), octree_type_offset_##T, skip_air);\
}

// a linked tree's (VoxelNode's) links: a node holding an entity (a block vox) in place of children
#define zox_node_add_link(name)\
\
static inline entity get_entity_##name(const name *node) {\
    return ((OctreeLink*) node->ptr)->value;\
}\
\
entity get_node_entity_##name(const name *node) {\
    return is_linked_##name(node) ? get_entity_##name(node) : 0;\
}\
\
void link_node_##name(name* node, entity e) {\
    if (!node->ptr) {\
        node->type = node_type_instance;\
        node->ptr = zox_malloc(sizeof(OctreeLink));\
        *(OctreeLink*) node->ptr = (OctreeLink) { e };\
    }\
}\
\
byte dispose_node_link_##name(name *node) {\
    if (!node || !is_linked_##name(node)) {\
        return 0;\
    }\
    return octree_unlink(node, octree_type_offset_##name);\
}\
\
byte destroy_node_link_##name(ecs *world, name *node) {\
    if (!node || !is_linked_##name(node)) {\
        return 0;\
    }\
    const entity e = get_entity_##name(node);\
    const byte did_destroy = zox_valid(e);\
    if (did_destroy) {\
        zox_delete(e)\
    }\
    octree_unlink(node, octree_type_offset_##name);\
    return did_destroy;\
}
