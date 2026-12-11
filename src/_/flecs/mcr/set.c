#define zox_set_data(e, T, data) \
    ecs_set_id(world, e, ecs_id(T), sizeof(T), &data);

#ifdef zox_debug
    #define zox_set(e, T, ...) {\
        if (!zox_valid(e)) zox_loge("Invalid E in zox_set [%s]", zox_getn(e)); \
        assert(zox_valid(e) && zox_alive(e)); \
        ecs_set_id(world, e, ecs_id(T), sizeof(T), &(T)__VA_ARGS__); \
    }
#else

    #define zox_set(e, T, ...) ecs_set_id(world, e, ecs_id(T), sizeof(T), &(T)__VA_ARGS__); \

#endif

#define zox_setv(e, T, v) \
    zox_set(e, T, { v })

#define zox_set_ptr(e, T, c) \
    ecs_set_ptr(world, e, T, &c)
#define zox_modified(e, T) \
    ecs_modified(world, e, T)

// a component to change in place: T* name = zox_getm(e, T)
#define zox_getm(e, T) \
    ecs_get_mut(world, e, T)

// sets a component's value in place (no set event): zox_setm(e, T, v)
#define zox_setm(e, T, v) \
    zox_getm(e, T)->value = v
