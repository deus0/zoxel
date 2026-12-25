typedef ecs_query_t query;

#define zox_query_prefabs(world, T) \
    ecs_query_iter(world, ecs_query(world, { \
        .expr = "[in] " #T, \
        .flags = EcsQueryMatchPrefab | EcsQueryMatchDisabled \
    }))

#define zox_sys_query()\
    ecs_query_t* query = it->ctx;\
    if (!query) {\
        return;\
    }

// a system's query in a function it calls, that returns `none` without one
#define zox_sys_query_or(none)\
    ecs_query_t* query = it->ctx;\
    if (!query) {\
        return none;\
    }

#define zox_sys_query_begin()\
    iter it2 = ecs_query_iter(world, query);

#define zox_sys_query_loop()\
    ecs_query_next(&it2)

// #define zox_sys_query_end() ;
#define zox_sys_query_end() ;
// Seems to be called internally now?
// ecs_query_fini(query);