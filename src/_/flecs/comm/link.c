#define zoxd_links2(T, ...)\
    zoxd(T);\
    zox_observe(on_destroyed_##T, EcsOnRemove, __VA_ARGS__)

