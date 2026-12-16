#define zox_malloc(size) \
    ecs_os_malloc(size)

#define zox_free(v) \
    ecs_os_free(v)

#define zox_realloc(v, size) \
    ecs_os_realloc(v, size)

#ifdef zox_tests
#define zox_allocation_count() \
    (ecs_os_api_malloc_count + ecs_os_api_calloc_count + ecs_os_api_realloc_count)
#endif
