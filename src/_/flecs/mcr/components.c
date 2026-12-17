#define zox_event_type(name, return_type, ...)\
    typedef struct {\
        return_type (*value)(__VA_ARGS__);\
    } name;

#define zoxc_function(name, return_type, ...)\
    typedef struct { \
        return_type (*value)(__VA_ARGS__); \
    } name; \
    zoxc_custom(name)

#define zox_define_entity_parent_component2(name, ...)\
    zoxd(name)\
    zox_observe(on_destroyed##_##name, EcsOnRemove, __VA_ARGS__)

#define zoxd_inherited(T) \
    ecs_add_pair(world, ecs_id(T), EcsOnInstantiate, EcsInherit)

#define zoxd_not_inherited(T) \
    ecs_add_pair(world, zox_id(T), EcsOnInstantiate, EcsDontInherit)

#define zox_copies_from_prefab(world, id) \
    (!ecs_has_pair(world, id, EcsOnInstantiate, EcsDontInherit))
