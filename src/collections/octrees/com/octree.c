// Octree Types
//  - every octree type uses the same functions (typed.c), only its type offset differs
//      - zoxc_octree_basic(T, default_value): byte only nodes { ptr, value }, type offset 0
//      - zoxc_octree_linked(T, default_value): nodes { ptr, value, type }, ptr is an OctreeLink when type is
//          node_type_instance
//  - zoxd_octree(T) registers it with its hooks

// NOTE: flecs copy/move assign into a constructed dst, which may hold a tree, so free it first
#define zoxc_octree(T, default_value, type_offset_value)\
zoxc_custom(T);\
zox_octree_functions(T, default_value, type_offset_value)\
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

#define zoxc_octree_basic(T, default_value)\
    zoxc_octree(T, default_value, 0)

#define zoxc_octree_linked(T, default_value)\
    zoxc_octree(T, default_value, offsetof(T, type))

#define zoxd_octree(T)\
    zoxd(T);\
    zox_define_hooks(T)
