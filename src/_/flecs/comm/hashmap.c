#define zoxc_hashmap(T, key)\
    \
    zoxc(T, key##_hashmap*); \
    \
    void dispose_##T(T* ptr) {\
        if (ptr->value) {\
            key##_hashmap_dispose(ptr->value);\
            ptr->value = NULL;\
        }\
    }\
    \
    zox_ctor(T, ptr, {\
        ptr->value = NULL;\
    })\
    \
    zox_dtor(T, ptr, {\
        dispose_##T(ptr);\
    })\
    \
    zox_copy(T, dst, src, {\
        if (dst->value && dst->value != src->value) {\
            key##_hashmap_dispose(dst->value);\
        }\
        dst->value = clone_##key##_hashmap(src->value);\
    })\
    \
    zox_move(T, dst, src, {\
        if (dst->value && dst->value != src->value) {\
            key##_hashmap_dispose(dst->value);\
        }\
        dst->value = src->value;\
        src->value = NULL;\
    })

#define zoxd_hashmap(T)\
    zoxd(T);\
    zox_define_hooks(T)
