// a packed quadtree component (fun/packed.c): zoxc_packed_quadtree(T), zoxd_quadtree(T) registers it with its hooks
//  - from_array_T makes it from a grid drawn first, fill_T from one value; getv_T reads a cell at any depth
//  - to refine one, has_T tells a finer map which of its cells to getv_T from the old one (tunk maps, tst tunk_refine)
#define zoxc_packed_quadtree(T)\
typedef PackedQuadtree T;\
zoxc_custom(T);\
static inline byte made_##T(const T* tree, byte depth) { return tree->side == 1 << depth; }\
static inline byte getv_##T(const T* tree, byte depth, byte2 position) { return packed_quadtree_value(tree, depth, position); }\
static inline byte has_##T(const T* tree, byte depth, byte2 position) { return packed_quadtree_has(tree, depth, position); }\
static inline void fill_##T(T* tree, byte depth, byte value) { packed_quadtree_fill(tree, depth, value); }\
static inline void from_array_##T(T* tree, byte depth, const byte* values) { packed_quadtree_from_array(tree, depth, values); }\
static inline void to_array_##T(const T* tree, byte depth, byte* values) { packed_quadtree_to_array(tree, depth, values); }\
static inline void clone_##T(T* dst, const T* src) { packed_quadtree_clone(dst, src); }\
static inline void dispose_##T(T* tree) { packed_quadtree_dispose(tree); }\
\
zox_ctor(T, ptr, {\
    *ptr = (T) { 0 };\
})\
\
zox_copy(T, dst, src, {\
    clone_##T(dst, src);\
})\
\
zox_move(T, dst, src, {\
    dispose_##T(dst);\
    *dst = *src;\
    *src = (T) { 0 };\
})\
\
zox_dtor(T, ptr, {\
    dispose_##T(ptr);\
})
