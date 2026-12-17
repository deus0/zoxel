#pragma once

extern unsigned int zox_unlinks_count;
typedef void (*zox_unlink_fun)(ecs* world, ecs_entity_t e, ecs_entity_t target);
void zox_on_unlink_internal(ecs* world, ecs_entity_t relation, zox_unlink_fun callback);

void zox_observer_internal(
    ecs* world,
    const char* name,
    ecs_iter_action_t callback,
    ecs_entity_t event,
    const char* expr,
    ecs_flags32_t query_flags,
    const char* file,
    int line);

#define zox_observe_expr(function, tag, _expr) {\
    zox_observer_internal(world, #function, function, tag, _expr, 0, __FILE__, __LINE__);\
}

// one that sees disabled entities too (a system and a plain observer skip them), i.e. freeing a hidden mesh's gpu buffers
#define zox_observe_disabled(function, tag, ...) {\
    zox_observer_internal(world, #function, function, tag, #__VA_ARGS__, EcsQueryMatchDisabled, __FILE__, __LINE__);\
}

#define zox_observe_id_changes(world, id_, changed_, function_) \
    ecs_observer_init(world, &(ecs_observer_desc_t) { \
        .query = { .terms = {{ .id = id_, .inout = EcsInOutNone }}, .flags = EcsQueryMatchDisabled }, \
        .events = { changed_, EcsOnRemove }, .callback = function_ \
    })

#define zox_relationship_pattern(definition) ecs_pair(definition, EcsWildcard)

#define zox_observe(function, tag, ...)\
    zox_observe_expr(function, tag, #__VA_ARGS__)

#define zox_observer(callback, event, ...) \
    zox_observer_internal( \
        world, \
        #callback, \
        callback, \
        event, \
        #__VA_ARGS__, \
        0, \
        __FILE__, \
        __LINE__)

#define zox_on_add(callback, ...) \
    zox_observer( \
        callback, \
        EcsOnAdd, \
        __VA_ARGS__)

#define zox_on_unlink(callback, T) \
    zox_on_unlink_internal(world, zox_id(T), callback)
