// Quadtree Types
//  - every quadtree type uses the same functions, only its value differs
//  - zoxc_quadtree(T, default_value): nodes { ptr, value }

#define zox_quadtree_functions(T, default_value)\
static inline void create_##T(T* node) { quadtree_create(node, sizeof(T), default_value); }\
static inline void collapse_##T(T* node) { quadtree_collapse(node, sizeof(T)); }\
static inline void clone_##T(T* dst, const T* src) { quadtree_clone(dst, src, sizeof(T)); }\
static inline void move_##T(T* dst, T* src) { quadtree_move(dst, src, sizeof(T), default_value); }\
static inline byte getv_##T(const T* node, byte depth, byte2 position) { return get_quadtree_value(node, depth, position, sizeof(T)); }\
static inline T* set_##T(T* node, byte depth, byte2 position, byte value) { return (T*) set_quadtree_value(node, depth, position, value, 1, sizeof(T)); }\
static inline byte reduce_##T(T* node) { return reduce_quadtree_node(node, sizeof(T)); }\
static inline size_t count_nodes_##T(const T* node) { return quadtree_count_nodes(node, sizeof(T)); }\
static inline void from_array_##T(T* node, byte depth, const byte* values) { quadtree_from_array(node, sizeof(T), depth, values); }\
static inline void to_array_##T(const T* node, byte depth, byte* values) { quadtree_to_array(node, sizeof(T), depth, values); }

// a quadtree component: flecs copy/move assign into a constructed dst, which may hold a tree, so free it first
#define zoxc_quadtree(T, default_value)\
zoxc_custom(T);\
zox_quadtree_functions(T, default_value)\
\
zox_ctor(T, ptr, {\
    create_##T(ptr);\
})\
\
zox_copy(T, dst, src, {\
    collapse_##T(dst);\
    clone_##T(dst, src);\
})\
\
zox_move(T, dst, src, {\
    collapse_##T(dst);\
    move_##T(dst, src);\
})\
\
zox_dtor(T, ptr, {\
    collapse_##T(ptr);\
})

#define zoxd_quadtree(T)\
    zoxd(T);\
    zox_define_hooks(T)
